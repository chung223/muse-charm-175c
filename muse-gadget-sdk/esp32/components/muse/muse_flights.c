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

/*
 * 附近的飛機，做成小程式讀得到的裝置「flights」。
 *
 * 小程式不能自己上網，所以由韌體去抓：有小程式在讀的時候，每隔幾秒向
 * adsb.lol（免費、不用金鑰的 ADS-B 資料）問一次指定位置附近的飛機，
 * 依距離排好留在記憶體裡。小程式先用 pick 動作選第幾架，再 dev_read。
 * 沒有小程式在讀就不連線。
 *
 * 位置用 USB 序列埠設定並存在 NVS：
 *   >flights.at=25.0777,121.2328,40    緯度,經度,半徑（公里）
 *   >flights                           回報目前的設定與上次抓到幾架
 */
#include "muse_flights.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "capabilities_registry.h"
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

static const char *TAG = "muse_flights";

#define NVS_NS "muse_fl"
#define BODY_MAX (64 * 1024)
#define STACK 8192
#define MAX_AC 16
#define PERIOD_MS 8000
#define WANTED_US (30 * 1000000LL)   /* 有人讀過之後這麼久內繼續抓 */
#define STALE_US (60 * 1000000LL)    /* 這麼久沒抓到新的就當作沒資料 */

typedef struct {
    char id[9];          /* 航班號，沒有就用註冊號或 ICAO 代碼 */
    float dist_km, bearing, alt_ft, speed_kt, track;
} aircraft_t;

static SemaphoreHandle_t s_lock;
static TaskHandle_t s_task;
static char *s_body;
static size_t s_body_len;
static aircraft_t s_ac[MAX_AC];
static int s_count = -1;             /* -1：還沒有資料 */
static int s_pick;
static int64_t s_read_us, s_fresh_us;
static int32_t s_lat_e6, s_lon_e6, s_radius_km;
static bool s_located;

static const capability_field_t s_fields[] = {
    {"count", "", -2, MAX_AC},       /* 幾架；-1 還沒抓到，-2 還沒設定位置 */
    {"dist", "km", 0, 500},
    {"bearing", "deg", 0, 360},      /* 從設定的位置看過去的方位，0 是北 */
    {"alt", "ft", 0, 60000},         /* 0：在地面 */
    {"speed", "kt", 0, 1000},
    {"track", "deg", -1, 360},       /* 機頭方向；-1 不知道 */
    {"id_a", "", 0, 2000000},        /* 航班號前 4 個字，37 進位（0 空白，1-26 A-Z，27-36 0-9） */
    {"id_b", "", 0, 2000000},        /* 後 4 個字 */
};

static const capability_field_t s_pick_params[] = { {"index", "", 0, MAX_AC - 1} };
static const capability_action_t s_actions[] = {
    { "pick", "Chooses which aircraft the next reading gives, 0 the nearest.", s_pick_params, 1, false },
};

static float pack4(const char *s)
{
    uint32_t v = 0;
    bool end = false;
    for (int i = 0; i < 4; i++) {
        char c = end ? 0 : s[i];
        int d = 0;
        if (!c) {
            end = true;
        } else if (c >= 'A' && c <= 'Z') {
            d = c - 'A' + 1;
        } else if (c >= 'a' && c <= 'z') {
            d = c - 'a' + 1;
        } else if (c >= '0' && c <= '9') {
            d = c - '0' + 27;
        }
        v = v * 37 + (uint32_t)d;
    }
    return (float)v;
}

static int flights_read(const capability_t *dev, float *values)
{
    (void)dev;
    int64_t now = esp_timer_get_time();
    memset(values, 0, sizeof(float) * 8);
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_read_us = now;
    int count = !s_located ? -2 : (s_count >= 0 && now - s_fresh_us > STALE_US ? -1 : s_count);
    values[0] = (float)count;
    if (count > 0) {
        const aircraft_t *a = &s_ac[s_pick < count ? s_pick : 0];
        values[1] = a->dist_km;
        values[2] = a->bearing;
        values[3] = a->alt_ft;
        values[4] = a->speed_kt;
        values[5] = a->track;
        values[6] = pack4(a->id);
        values[7] = pack4(strlen(a->id) > 4 ? a->id + 4 : "");
    }
    xSemaphoreGive(s_lock);
    if (s_task) {
        xTaskNotifyGive(s_task);
    }
    return 8;
}

static int flights_call(const capability_t *dev, int action, const float *params, int n_params, const char *text)
{
    (void)dev;
    (void)text;
    if (action != 0 || n_params < 1) {
        return -1;
    }
    int i = (int)params[0];
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_pick = i < 0 ? 0 : (i >= MAX_AC ? MAX_AC - 1 : i);
    xSemaphoreGive(s_lock);
    return 0;
}

static const capability_t s_flights = {
    .name = "flights",
    .desc = "Aircraft in the air near a set place, nearest first, from adsb.lol while an app reads it.",
    .fields = s_fields,
    .n_fields = 8,
    .rate = 0,
    .actions = s_actions,
    .n_actions = 1,
    .read = flights_read,
    .call = flights_call,
};

/* 在 [p, end) 裡找 "key": 後面的值，找不到回 NULL。 */
static const char *value_of(const char *p, const char *end, const char *key)
{
    char pat[20];
    int n = snprintf(pat, sizeof(pat), "\"%s\":", key);
    for (; p + n <= end; p++) {
        if (*p == '"' && !memcmp(p, pat, (size_t)n)) {
            p += n;
            while (p < end && *p == ' ') {
                p++;
            }
            return p;
        }
    }
    return NULL;
}

static bool number_of(const char *p, const char *end, const char *key, float *out)
{
    const char *v = value_of(p, end, key);
    if (!v || v >= end || !(*v == '-' || (*v >= '0' && *v <= '9'))) {
        return false;
    }
    *out = strtof(v, NULL);
    return true;
}

static void text_of(const char *p, const char *end, const char *key, char *out, size_t size)
{
    const char *v = value_of(p, end, key);
    size_t n = 0;
    out[0] = 0;
    if (!v || v >= end || *v != '"') {
        return;
    }
    for (v++; v < end && *v != '"' && n + 1 < size; v++) {
        if (*v != ' ' && *v != '-') {
            out[n++] = *v;
        }
    }
    out[n] = 0;
}

static int by_distance(const void *a, const void *b)
{
    float d = ((const aircraft_t *)a)->dist_km - ((const aircraft_t *)b)->dist_km;
    return d < 0 ? -1 : d > 0;
}

/* 把回來的 JSON 掃一遍：只看 "ac":[ 裡每個 {…}，不建整棵樹，省記憶體。 */
static int parse(const char *body, size_t len, float lat0, float lon0, float radius_km, aircraft_t *out)
{
    const char *end = body + len;
    const char *p = value_of(body, end, "ac");
    int count = 0;
    if (!p || p >= end || *p != '[') {
        return -1;
    }
    const float rad = 0.0174532925f;
    while (p < end) {
        while (p < end && *p != '{' && *p != ']') {
            p++;
        }
        if (p >= end || *p == ']') {
            break;
        }
        const char *start = p;
        int depth = 0;
        bool quoted = false;
        for (; p < end; p++) {
            if (*p == '"' && p[-1] != '\\') {
                quoted = !quoted;
            } else if (!quoted && *p == '{') {
                depth++;
            } else if (!quoted && *p == '}' && --depth == 0) {
                p++;
                break;
            }
        }
        aircraft_t a = {0};
        float lat, lon;
        if (!number_of(start, p, "lat", &lat) || !number_of(start, p, "lon", &lon)) {
            continue;
        }
        float dy = (lat - lat0) * 111.2f;
        float dx = (lon - lon0) * 111.2f * cosf(lat0 * rad);
        a.dist_km = sqrtf(dx * dx + dy * dy);
        if (a.dist_km > radius_km) {
            continue;
        }
        a.bearing = atan2f(dx, dy) / rad;
        if (a.bearing < 0) {
            a.bearing += 360;
        }
        if (!number_of(start, p, "alt_baro", &a.alt_ft)) {
            a.alt_ft = 0;   /* "ground" */
        }
        number_of(start, p, "gs", &a.speed_kt);
        if (!number_of(start, p, "track", &a.track)) {
            a.track = -1;
        }
        text_of(start, p, "flight", a.id, sizeof(a.id));
        if (!a.id[0]) {
            text_of(start, p, "r", a.id, sizeof(a.id));
        }
        if (!a.id[0]) {
            text_of(start, p, "hex", a.id, sizeof(a.id));
        }
        if (count < MAX_AC) {
            out[count++] = a;
        } else {
            /* 滿了：比最遠的近才換掉它 */
            int far = 0;
            for (int i = 1; i < MAX_AC; i++) {
                if (out[i].dist_km > out[far].dist_km) {
                    far = i;
                }
            }
            if (a.dist_km < out[far].dist_km) {
                out[far] = a;
            }
        }
    }
    qsort(out, (size_t)count, sizeof(out[0]), by_distance);
    return count;
}

static esp_err_t on_http(esp_http_client_event_t *e)
{
    if (e->event_id == HTTP_EVENT_ON_DATA && e->data_len > 0) {
        size_t n = (size_t)e->data_len;
        if (s_body_len + n > BODY_MAX) {
            n = BODY_MAX - s_body_len;
        }
        memcpy(s_body + s_body_len, e->data, n);
        s_body_len += n;
    }
    return ESP_OK;
}

static void fetch(void)
{
    static aircraft_t found[MAX_AC];
    xSemaphoreTake(s_lock, portMAX_DELAY);
    float lat = s_lat_e6 / 1e6f, lon = s_lon_e6 / 1e6f;
    int radius = (int)s_radius_km;
    bool located = s_located;
    xSemaphoreGive(s_lock);
    if (!located) {
        return;
    }
    char url[96];
    int nm = (int)(radius / 1.852f) + 1;   /* 這個 API 的半徑是海里 */
    snprintf(url, sizeof(url), "https://api.adsb.lol/v2/point/%.4f/%.4f/%d", (double)lat, (double)lon, nm > 250 ? 250 : nm);
    esp_http_client_config_t cfg = {
        .url = url,
        .timeout_ms = 12000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .event_handler = on_http,
        .buffer_size = 2048,
        .user_agent = "muse-gadget-flights/0.1",
    };
    int64_t t0 = esp_timer_get_time();
    s_body_len = 0;
    esp_http_client_handle_t http = esp_http_client_init(&cfg);
    if (!http) {
        return;
    }
    esp_err_t err = esp_http_client_perform(http);
    int status = err == ESP_OK ? esp_http_client_get_status_code(http) : 0;
    esp_http_client_cleanup(http);
    if (err != ESP_OK || status != 200) {
        ESP_LOGW(TAG, "no aircraft list (%s, HTTP %d)", esp_err_to_name(err), status);
        if (status == 429) {
            vTaskDelay(pdMS_TO_TICKS(60000));   /* 被限流就停一分鐘，不硬試 */
        }
        return;
    }
    int count = parse(s_body, s_body_len, lat, lon, (float)radius, found);
    if (count < 0) {
        ESP_LOGW(TAG, "list not understood (%u bytes)", (unsigned)s_body_len);
        return;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    memcpy(s_ac, found, sizeof(s_ac));
    s_count = count;
    s_fresh_us = esp_timer_get_time();
    xSemaphoreGive(s_lock);
    ESP_LOGI(TAG, "%d aircraft within %d km (%u bytes, %d ms)", count, radius, (unsigned)s_body_len,
             (int)((esp_timer_get_time() - t0) / 1000));
}

static void flights_task(void *arg)
{
    (void)arg;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        for (;;) {
            xSemaphoreTake(s_lock, portMAX_DELAY);
            bool wanted = esp_timer_get_time() - s_read_us < WANTED_US;
            xSemaphoreGive(s_lock);
            if (!wanted) {
                break;
            }
            fetch();
            vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
        }
    }
}

void muse_flights_init(void)
{
    s_lock = xSemaphoreCreateMutex();
    s_body = heap_caps_malloc_prefer(BODY_MAX, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_DEFAULT);
    if (!s_lock || !s_body) {
        ESP_LOGW(TAG, "no memory");
        return;
    }
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) == ESP_OK) {
        s_located = nvs_get_i32(h, "lat", &s_lat_e6) == ESP_OK && nvs_get_i32(h, "lon", &s_lon_e6) == ESP_OK &&
                    nvs_get_i32(h, "km", &s_radius_km) == ESP_OK;
        nvs_close(h);
    }
    if (xTaskCreatePinnedToCoreWithCaps(flights_task, "muse_flights", STACK, NULL, 3, &s_task, tskNO_AFFINITY,
                                        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) != pdPASS &&
        xTaskCreate(flights_task, "muse_flights", STACK, NULL, 3, &s_task) != pdPASS) {
        ESP_LOGW(TAG, "no task");
        s_task = NULL;
        return;
    }
    capabilities_registry_register(&s_flights);
    ESP_LOGI(TAG, "aircraft near %s", s_located ? "the set place" : "nowhere yet (>flights.at=lat,lon,km)");
}

bool muse_flights_console(const char *line)
{
    if (!strcmp(line, "flights")) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        if (s_located) {
            printf("@flights at %.4f,%.4f within %d km, %d aircraft\n", s_lat_e6 / 1e6, s_lon_e6 / 1e6, (int)s_radius_km,
                   s_count);
        } else {
            printf("@flights no place set\n");
        }
        xSemaphoreGive(s_lock);
        return true;
    }
    if (strncmp(line, "flights.at=", 11)) {
        return false;
    }
    float lat, lon, km = 40;
    if (sscanf(line + 11, "%f,%f,%f", &lat, &lon, &km) < 2 || lat < -90 || lat > 90 || lon < -180 || lon > 180 ||
        km < 5 || km > 400) {
        printf("@flights error: lat,lon,km\n");
        return true;
    }
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        nvs_set_i32(h, "lat", (int32_t)lroundf(lat * 1e6f));
        nvs_set_i32(h, "lon", (int32_t)lroundf(lon * 1e6f));
        nvs_set_i32(h, "km", (int32_t)km);
        err = nvs_commit(h);
        nvs_close(h);
    }
    if (err != ESP_OK) {
        printf("@flights error: %s\n", esp_err_to_name(err));
        return true;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_lat_e6 = (int32_t)lroundf(lat * 1e6f);
    s_lon_e6 = (int32_t)lroundf(lon * 1e6f);
    s_radius_km = (int32_t)km;
    s_located = true;
    s_count = -1;
    xSemaphoreGive(s_lock);
    printf("@flights ok\n");
    return true;
}
