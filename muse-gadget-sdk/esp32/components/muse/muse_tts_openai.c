/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "muse_tts_openai.h"

#include <stdio.h>
#include <string.h>

#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"
#include "sdkconfig.h"

#include "muse_tts.h"

static const char *TAG = "muse_tts_openai";

#define NVS_NS "muse_tts"
#define NVS_KEY "key"
#define KEY_MAX 256
#define TEXT_MAX 4000                 /* the API takes 4096 characters */
#define BODY_MAX (TEXT_MAX * 6 + 1024) /* every byte as \u00XX, and the rest of the JSON */
#define MP3_MAX (256 * 1024)          /* 128 kbps: half a minute ahead of the speaker */
#define CHUNK 2048
#define STACK 8192

static SemaphoreHandle_t s_lock;
static TaskHandle_t s_task;
static char s_key[KEY_MAX];
static char *s_text;        /* the message asked for, until the task takes it */
static char *s_body;        /* the task's request */
static uint8_t *s_mp3;      /* [s_r, s_w) has arrived and isn't read yet */
static size_t s_r, s_w;
static uint32_t s_gen;      /* start() and cancel() make a new one */
static muse_tts_state_t s_state = MUSE_TTS_IDLE;

/* Speaking ahead: the reply's first sentence is asked for while the rest of
 * the reply is still being written (muse_tts_openai_ahead). When the session
 * then starts the whole message, the request already running is adopted and
 * the rest of the text follows it as a second request into the same buffer. */
#define AHEAD_MIN 12                  /* bytes: four CJK characters */
#define AHEAD_MAX 600
#define AHEAD_WAIT_US (20 * 1000000LL) /* not adopted this long after its audio: dropped */
static char s_ahead[AHEAD_MAX + 1];   /* the sentence asked for ahead; "" when none */
static bool s_ahead_tried;            /* one try a turn (muse_tts_openai_warm resets it) */
static bool s_adopted;                /* the session started the message the sentence opens */
static char *s_rest;                  /* what follows the sentence, once adopted */

static void *big_alloc(size_t n)
{
    return heap_caps_malloc_prefer(n, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_DEFAULT);
}

/* `text` as a JSON string's contents. Markdown's marks are left out: they
 * would be read aloud. */
static size_t json_text(char *out, size_t cap, const char *text)
{
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p && n + 8 < cap; p++) {
        if (*p == '*' || *p == '#' || *p == '`') {
            continue;
        }
        if (*p == '"' || *p == '\\') {
            out[n++] = '\\';
            out[n++] = (char)*p;
        } else if (*p == '\n') {
            out[n++] = '\\';
            out[n++] = 'n';
        } else if (*p < 0x20) {
            out[n++] = ' ';
        } else {
            out[n++] = (char)*p;
        }
    }
    out[n] = 0;
    return n;
}

static bool current(uint32_t gen)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    bool yes = gen == s_gen;
    xSemaphoreGive(s_lock);
    return yes;
}

static void finish(uint32_t gen, muse_tts_state_t state)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (gen == s_gen) {
        s_state = state;
    }
    xSemaphoreGive(s_lock);
}

/* Appends what arrived, waiting for the session to read when the buffer is
 * full. False once the request is no longer the current one. */
static bool append(uint32_t gen, const uint8_t *data, size_t len)
{
    while (len) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        if (gen != s_gen) {
            xSemaphoreGive(s_lock);
            return false;
        }
        if (s_r && s_w + len > MP3_MAX) {
            memmove(s_mp3, s_mp3 + s_r, s_w - s_r);
            s_w -= s_r;
            s_r = 0;
        }
        size_t n = MP3_MAX - s_w < len ? MP3_MAX - s_w : len;
        memcpy(s_mp3 + s_w, data, n);
        s_w += n;
        xSemaphoreGive(s_lock);
        data += n;
        len -= n;
        if (len) {
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }
    return true;
}

#define SPEECH_URL "https://api.openai.com/v1/audio/speech"
#define WARM_URL "https://api.openai.com/v1/models/" CONFIG_MUSE_TTS_OPENAI_MODEL
#define WARM_US (45 * 1000000LL)   /* a connection made at the press is used for a reply this soon after */

/* The task's connection: made at the press (warm), so the reply's request
 * doesn't wait for a TLS handshake, and closed after each reply. */
static esp_http_client_handle_t s_http;
static int64_t s_warm_us;
static volatile bool s_want_warm;

static esp_http_client_handle_t client_new(const char *url, esp_http_client_method_t method)
{
    char auth[KEY_MAX + 16];
    esp_http_client_config_t cfg = {
        .url = url,
        .method = method,
        .timeout_ms = 20000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .buffer_size = 2048,
        .buffer_size_tx = 1024,
        .keep_alive_enable = true,
    };
    esp_http_client_handle_t http = esp_http_client_init(&cfg);
    if (http) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        snprintf(auth, sizeof(auth), "Bearer %s", s_key);
        xSemaphoreGive(s_lock);
        esp_http_client_set_header(http, "Authorization", auth);
        memset(auth, 0, sizeof(auth));
    }
    return http;
}

static void client_drop(void)
{
    if (s_http) {
        esp_http_client_close(s_http);
        esp_http_client_cleanup(s_http);
        s_http = NULL;
    }
}

/* Connects ahead of the reply: a small request, whose connection is kept. */
static void warm(void)
{
    int64_t t0 = esp_timer_get_time();
    if (s_http && t0 - s_warm_us < WARM_US / 2) {
        return;
    }
    client_drop();
    s_http = client_new(WARM_URL, HTTP_METHOD_GET);
    if (!s_http) {
        return;
    }
    esp_err_t err = esp_http_client_perform(s_http);
    int status = err == ESP_OK ? esp_http_client_get_status_code(s_http) : 0;
    if (err != ESP_OK || status != 200 || !esp_http_client_is_persistent_connection(s_http)) {
        ESP_LOGW(TAG, "no connection ahead of the reply (%s, HTTP %d)", esp_err_to_name(err), status);
        client_drop();
        return;
    }
    s_warm_us = esp_timer_get_time();
    ESP_LOGI(TAG, "connected ahead of the reply in %d ms", (int)((s_warm_us - t0) / 1000));
}

/* Sends the request and reads the answer's head. On the kept connection a
 * failure may only mean the server closed it: the caller tries once more on a
 * new one. */
static bool request(size_t body_len)
{
    esp_http_client_set_header(s_http, "Content-Type", "application/json");
    esp_err_t err = esp_http_client_open(s_http, (int)body_len);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "can't reach the speech service: %s", esp_err_to_name(err));
        return false;
    }
    if (esp_http_client_write(s_http, s_body, (int)body_len) != (int)body_len) {
        ESP_LOGW(TAG, "request not sent");
        return false;
    }
    if (esp_http_client_fetch_headers(s_http) < 0) {
        ESP_LOGW(TAG, "no answer");
        return false;
    }
    return true;
}

static muse_tts_state_t speak(uint32_t gen, bool more)
{
    static uint8_t chunk[CHUNK];
    int64_t t0 = esp_timer_get_time();
    size_t body_len = strlen(s_body), total = 0;
    muse_tts_state_t end = MUSE_TTS_FAILED;
    bool kept = s_http && t0 - s_warm_us < WARM_US;
    bool ok = false;
    if (kept) {
        esp_http_client_set_url(s_http, SPEECH_URL);
        esp_http_client_set_method(s_http, HTTP_METHOD_POST);
        ok = request(body_len);
    }
    if (!ok) {
        client_drop();
        kept = false;
        s_http = client_new(SPEECH_URL, HTTP_METHOD_POST);
        ok = s_http && request(body_len);
    }
    if (!ok) {
        /* said by request() */
    } else if (esp_http_client_get_status_code(s_http) != 200) {
        int n = esp_http_client_read(s_http, (char *)chunk, 200);
        ESP_LOGW(TAG, "HTTP %d: %.*s", esp_http_client_get_status_code(s_http), n > 0 ? n : 0, (const char *)chunk);
    } else {
        for (;;) {
            int n = esp_http_client_read(s_http, (char *)chunk, sizeof(chunk));
            if (n < 0) {
                ESP_LOGW(TAG, "read failed after %u bytes", (unsigned)total);
                break;
            }
            if (n == 0) {
                if (esp_http_client_is_complete_data_received(s_http)) {
                    end = MUSE_TTS_DONE;
                } else {
                    ESP_LOGW(TAG, "stream ended early after %u bytes", (unsigned)total);
                }
                break;
            }
            if (!total) {
                ESP_LOGI(TAG, "first audio after %d ms (%s connection)", (int)((esp_timer_get_time() - t0) / 1000),
                         kept ? "kept" : "new");
            }
            total += (size_t)n;
            if (!append(gen, chunk, (size_t)n)) {
                end = MUSE_TTS_IDLE;   /* cancelled, or another message started */
                break;
            }
        }
    }
    if (more && end == MUSE_TTS_DONE) {
        s_warm_us = esp_timer_get_time();   /* the rest of the reply goes out on this connection */
    } else {
        client_drop();
    }
    if (end != MUSE_TTS_IDLE) {
        ESP_LOGI(TAG, "%s: %u bytes of MP3 in %d ms", end == MUSE_TTS_DONE ? "spoken" : "failed", (unsigned)total,
                 (int)((esp_timer_get_time() - t0) / 1000));
    }
    return end;
}

/* s_body for `text`. Called with s_lock held. */
static void build_body(const char *text)
{
    int n = snprintf(s_body, BODY_MAX, "{\"model\":\"%s\",\"voice\":\"%s\",\"response_format\":\"mp3\",",
                     CONFIG_MUSE_TTS_OPENAI_MODEL, CONFIG_MUSE_TTS_OPENAI_VOICE);
    if (CONFIG_MUSE_TTS_OPENAI_INSTRUCTIONS[0]) {
        n += snprintf(s_body + n, BODY_MAX - n, "\"instructions\":\"");
        n += (int)json_text(s_body + n, BODY_MAX - n, CONFIG_MUSE_TTS_OPENAI_INSTRUCTIONS);
        n += snprintf(s_body + n, BODY_MAX - n, "\",");
    }
    n += snprintf(s_body + n, BODY_MAX - n, "\"input\":\"");
    n += (int)json_text(s_body + n, BODY_MAX - n - 4, text);
    snprintf(s_body + n, BODY_MAX - n, "\"}");
}

/* Anything in `text` to say aloud (not only spaces and Markdown's marks). */
static bool speakable(const char *text)
{
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        if (*p > ' ' && *p != '*' && *p != '#' && *p != '`') {
            return true;
        }
    }
    return false;
}

static void tts_task(void *arg)
{
    (void)arg;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        xSemaphoreTake(s_lock, portMAX_DELAY);
        uint32_t gen = s_gen;
        bool go = s_state == MUSE_TTS_RUNNING;
        bool ahead = go && s_ahead[0];   /* set only while its request is the current one */
        if (go) {
            build_body(ahead ? s_ahead : s_text);
        }
        xSemaphoreGive(s_lock);
        if (s_want_warm) {
            s_want_warm = false;
            if (!go) {
                warm();
            }
        }
        if (!go || !current(gen)) {
            continue;
        }
        muse_tts_state_t end = speak(gen, ahead);
        if (ahead && end == MUSE_TTS_DONE) {
            /* The sentence is in the buffer. The session starts its message
             * when the reply's text is whole: then the rest follows. */
            int64_t t0 = esp_timer_get_time();
            bool rest = false;
            for (;;) {
                xSemaphoreTake(s_lock, portMAX_DELAY);
                bool mine = gen == s_gen, adopted = s_adopted;
                if (mine && adopted && speakable(s_rest)) {
                    build_body(s_rest);
                    rest = true;
                } else if (mine && !adopted && esp_timer_get_time() - t0 > AHEAD_WAIT_US) {
                    s_gen++;   /* nobody came for it */
                    s_r = s_w = 0;
                    s_state = MUSE_TTS_IDLE;
                    s_ahead[0] = 0;
                    mine = false;
                }
                xSemaphoreGive(s_lock);
                if (!mine || adopted) {
                    break;
                }
                ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(50));
            }
            if (rest && current(gen)) {
                end = speak(gen, false);
            } else {
                client_drop();
                if (!current(gen)) {
                    end = MUSE_TTS_IDLE;
                }
            }
        }
        if (end != MUSE_TTS_IDLE) {
            finish(gen, end);
        }
    }
}

/* ---- The provider (called on the session's task; none of these block) ---- */

static bool tts_start(const char *text)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    bool ok = s_key[0] != 0;
    size_t ahead = strlen(s_ahead);
    if (ok && ahead && !s_adopted && s_state == MUSE_TTS_RUNNING && !strncmp(text, s_ahead, ahead)) {
        /* The message opens with the sentence asked for ahead: its audio is
         * here or on its way, and the rest of the text follows it. */
        size_t n = strlen(text + ahead);
        if (n > TEXT_MAX) {
            n = TEXT_MAX;
            while (n && ((unsigned char)text[ahead + n] & 0xC0) == 0x80) {
                n--;
            }
        }
        memcpy(s_rest, text + ahead, n);
        s_rest[n] = 0;
        s_adopted = true;
        xSemaphoreGive(s_lock);
        xTaskNotifyGive(s_task);
        ESP_LOGI(TAG, "the first %u bytes were asked for ahead; %u follow", (unsigned)ahead, (unsigned)n);
        return true;
    }
    s_ahead[0] = 0;
    s_adopted = false;
    if (ok) {
        size_t n = strlen(text);
        if (n > TEXT_MAX) {
            n = TEXT_MAX;
            while (n && ((unsigned char)text[n] & 0xC0) == 0x80) {
                n--;   /* not in the middle of a character */
            }
        }
        memcpy(s_text, text, n);
        s_text[n] = 0;
        s_gen++;
        s_r = s_w = 0;
        s_state = MUSE_TTS_RUNNING;
    }
    xSemaphoreGive(s_lock);
    if (ok) {
        xTaskNotifyGive(s_task);
    }
    return ok;
}

static size_t tts_read(uint8_t *buf, size_t len)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    size_t n = s_w - s_r < len ? s_w - s_r : len;
    memcpy(buf, s_mp3 + s_r, n);
    s_r += n;
    if (s_r == s_w) {
        s_r = s_w = 0;
    }
    xSemaphoreGive(s_lock);
    return n;
}

static muse_tts_state_t tts_state(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    muse_tts_state_t st = s_state;
    xSemaphoreGive(s_lock);
    return st;
}

static void tts_cancel(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_gen++;
    s_r = s_w = 0;
    s_state = MUSE_TTS_IDLE;
    s_ahead[0] = 0;
    s_adopted = false;
    xSemaphoreGive(s_lock);
}

/* The end of the first sentence in `text` (bytes), or 0 if it isn't whole yet
 * or is too short or long to ask for on its own. */
static size_t first_sentence(const char *text)
{
    const unsigned char *p = (const unsigned char *)text;
    for (size_t i = 0; p[i] && i < AHEAD_MAX; i++) {
        size_t end = 0;
        if (p[i] == '\n') {
            end = i + 1;
        } else if ((p[i] == '.' || p[i] == '!' || p[i] == '?') && (p[i + 1] == ' ' || p[i + 1] == '\n')) {
            end = i + 1;
        } else if (p[i] == 0xE3 && p[i + 1] == 0x80 && p[i + 2] == 0x82) {   /* 。 */
            end = i + 3;
        } else if (p[i] == 0xEF && p[i + 1] == 0xBC && (p[i + 2] == 0x81 || p[i + 2] == 0x9F)) {   /* ！？ */
            end = i + 3;
        }
        if (end >= AHEAD_MIN && end <= AHEAD_MAX) {
            return end;
        }
    }
    return 0;
}

void muse_tts_openai_ahead(const char *text)
{
    if (!s_task || !text) {
        return;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    size_t n = s_key[0] && !s_ahead_tried && s_state != MUSE_TTS_RUNNING ? first_sentence(text) : 0;
    if (n) {
        s_ahead_tried = true;
        memcpy(s_ahead, text, n);
        s_ahead[n] = 0;
        if (speakable(s_ahead)) {
            s_adopted = false;
            s_rest[0] = 0;
            s_gen++;
            s_r = s_w = 0;
            s_state = MUSE_TTS_RUNNING;
        } else {
            s_ahead[0] = 0;
            n = 0;
        }
    }
    xSemaphoreGive(s_lock);
    if (n) {
        ESP_LOGI(TAG, "asking for the first sentence ahead (%u bytes)", (unsigned)n);
        xTaskNotifyGive(s_task);
    }
}

static const muse_tts_provider_t s_provider = {
    .start = tts_start,
    .read = tts_read,
    .state = tts_state,
    .cancel = tts_cancel,
};

static void key_load(void)
{
    nvs_handle_t h;
    size_t len = sizeof(s_key);
    s_key[0] = 0;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) == ESP_OK) {
        if (nvs_get_str(h, NVS_KEY, s_key, &len) != ESP_OK) {
            s_key[0] = 0;
        }
        nvs_close(h);
    }
}

void muse_tts_openai_init(void)
{
    if (s_lock) {
        return;
    }
    s_lock = xSemaphoreCreateMutex();
    s_text = big_alloc(TEXT_MAX + 1);
    s_body = big_alloc(BODY_MAX);
    s_mp3 = big_alloc(MP3_MAX);
    s_rest = big_alloc(TEXT_MAX + 1);
    if (!s_lock || !s_text || !s_body || !s_mp3 || !s_rest) {
        ESP_LOGE(TAG, "no memory: replies stay text");
        return;
    }
    key_load();
    if (xTaskCreatePinnedToCoreWithCaps(tts_task, "muse_tts", STACK, NULL, 4, &s_task, tskNO_AFFINITY,
                                        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) != pdPASS &&
        xTaskCreate(tts_task, "muse_tts", STACK, NULL, 4, &s_task) != pdPASS) {
        ESP_LOGE(TAG, "no task: replies stay text");
        return;
    }
    muse_tts_set_provider(&s_provider);
    ESP_LOGI(TAG, "replies spoken by %s (%s)%s", CONFIG_MUSE_TTS_OPENAI_MODEL, CONFIG_MUSE_TTS_OPENAI_VOICE,
             s_key[0] ? "" : ": no key yet (>tts.key=...)");
}

void muse_tts_openai_warm(void)
{
    if (s_task && s_key[0]) {
        /* A new turn: a sentence asked for ahead that nobody started is dropped. */
        xSemaphoreTake(s_lock, portMAX_DELAY);
        s_ahead_tried = false;
        if (s_ahead[0] && !s_adopted) {
            s_gen++;
            s_r = s_w = 0;
            s_state = MUSE_TTS_IDLE;
            s_ahead[0] = 0;
        }
        xSemaphoreGive(s_lock);
        s_want_warm = true;
        xTaskNotifyGive(s_task);
    }
}

bool muse_tts_openai_console(const char *line)
{
    if (!s_lock || strncmp(line, "tts", 3)) {
        return false;
    }
    if (!strncmp(line, "tts.key=", 8)) {
        const char *key = line + 8;
        size_t len = strlen(key);
        nvs_handle_t h;
        esp_err_t err = len < KEY_MAX ? nvs_open(NVS_NS, NVS_READWRITE, &h) : ESP_ERR_INVALID_SIZE;
        if (err == ESP_OK) {
            err = len ? nvs_set_str(h, NVS_KEY, key) : nvs_erase_key(h, NVS_KEY);
            if (err == ESP_ERR_NVS_NOT_FOUND) {
                err = ESP_OK;
            }
            if (err == ESP_OK) {
                err = nvs_commit(h);
            }
            nvs_close(h);
        }
        if (err == ESP_OK) {
            xSemaphoreTake(s_lock, portMAX_DELAY);
            memcpy(s_key, key, len + 1);
            xSemaphoreGive(s_lock);
        }
        printf("@tts %s\n", err == ESP_OK ? "ok" : esp_err_to_name(err));
        fflush(stdout);
        return true;
    }
    if (!line[3] || !strcmp(line + 3, "?")) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        size_t len = strlen(s_key);
        xSemaphoreGive(s_lock);
        if (len) {
            printf("@tts key %u, %s, %s\n", (unsigned)len, CONFIG_MUSE_TTS_OPENAI_MODEL, CONFIG_MUSE_TTS_OPENAI_VOICE);
        } else {
            printf("@tts no key\n");
        }
        fflush(stdout);
        return true;
    }
    return false;
}
