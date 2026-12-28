// 在電腦上跑 OpenAI 範例真正的 View.cpp：狀態用環境變數指定，畫完存成 RGB565。
#include "Board.hpp"
#include "bsp/esp32_s3_touch_amoled_1_75c.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static live_esp32_status_t g_state;
static live_transcript_t g_text;
static bool g_wifi = true;
static int g_started, g_stopped;
static uint16_t g_fb[466 * 466];
static uint8_t g_buf[466 * 466 * 2];

extern "C" {
void live_esp32_status(live_esp32_status_t *s) { *s = g_state; }
void live_esp32_transcripts(live_transcript_t *t) { *t = g_text; }
esp_err_t live_esp32_start(void) { ++g_started; return ESP_OK; }
void live_esp32_stop(void) { ++g_stopped; }
}
namespace board { bool wifi_ready() { return g_wifi; } }

esp_err_t esp_lv_adapter_init(const esp_lv_adapter_config_t *) { lv_init(); return ESP_OK; }
esp_err_t bsp_display_new(const bsp_display_config_t *, esp_lcd_panel_handle_t *, esp_lcd_panel_io_handle_t *) { return ESP_OK; }
lv_display_t *esp_lv_adapter_register_display(const esp_lv_adapter_display_config_t *c) {
  auto *d = lv_display_create(c->profile.hor_res, c->profile.ver_res);
  lv_display_set_buffers(d, g_buf, nullptr, sizeof(g_buf), LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(d, [](lv_display_t *disp, const lv_area_t *, uint8_t *) { lv_display_flush_ready(disp); });
  return d;
}
esp_err_t bsp_touch_new(const bsp_display_cfg_t *, esp_lcd_touch_handle_t *) { return ESP_OK; }
void *esp_lv_adapter_register_touch(const esp_lv_adapter_touch_config_t *c) { return c->display; }
esp_err_t esp_lv_adapter_start() { return ESP_OK; }
esp_err_t bsp_display_brightness_set(int) { return ESP_OK; }
esp_err_t bsp_display_lock(uint32_t) { return ESP_OK; }
void bsp_display_unlock() {}

static void add(live_speaker_t who, const char *text) {
  auto &b = g_text.blocks[g_text.count++];
  b.speaker = who;
  b.id = g_text.count;
  snprintf(b.text, sizeof(b.text), "%s", text);
  g_text.last_speaker = who;
  g_text.revision++;
}
static void run(int ms) {
  for (int t = 0; t < ms; t += 10) { lv_tick_inc(10); lv_timer_handler(); }
}
int main(int argc, char **argv) {
  const std::string scene = argc > 1 ? argv[1] : "idle";
  const char *out = argc > 2 ? argv[2] : "out.rgb565";
  snprintf(g_state.status, sizeof(g_state.status), "Ready - tap Start");
  if (scene == "wifi") g_wifi = false;
  else if (scene == "connecting") { g_state.busy = true; snprintf(g_state.status, sizeof(g_state.status), "Creating Live session"); }
  else if (scene == "failed") snprintf(g_state.status, sizeof(g_state.status), "Live did not start - press again to retry");
  else if (scene == "unknown") snprintf(g_state.status, sizeof(g_state.status), "Peer lifecycle test passed");
  else if (scene == "talk" || scene == "talk2" || scene == "translate") {
    g_state.busy = g_state.active = true;
    if (scene == "talk") {
      add(LIVE_SPEAKER_USER, "明天台北會下雨嗎？");
      add(LIVE_SPEAKER_ASSISTANT, "明天台北白天多雲，午後有短暫陣雨，氣溫 18 到 22 度，出門記得帶傘。");
    } else if (scene == "talk2") {
      add(LIVE_SPEAKER_USER, "幫我想三個週末可以去的地方");
      add(LIVE_SPEAKER_ASSISTANT, "可以去陽明山走步道、到淡水看夕陽，或是去九份逛老街喝茶！要我查天氣嗎？");
    } else {
      add(LIVE_SPEAKER_USER, "請幫我翻譯成日文：請問這班電車有到新宿嗎？");
      add(LIVE_SPEAKER_ASSISTANT, "すみません、この電車は新宿に行きますか？");
      add(LIVE_SPEAKER_USER, "はい、三つ目の駅です。");
      add(LIVE_SPEAKER_ASSISTANT, "有的，第三站就是。");
    }
    g_state.transcript_revision = g_text.revision;
  } else if (scene == "ended" || scene == "ended-tap-muse") {
    snprintf(g_state.status, sizeof(g_state.status), "Session ended");
    auto &u = g_state.usage;
    u.started = u.seconds_available = u.seconds_final = u.tokens_available = true;
    u.seconds = 42.5; u.input_tokens = 1820; u.output_tokens = 356; u.total_tokens = 2176; u.responses = 1;
    snprintf(u.frontend_model, sizeof(u.frontend_model), "live-voice-model");
    snprintf(u.backend_model, sizeof(u.backend_model), "responses-model");
  }
  board::view_init();
  run(400);
  auto *screen = lv_screen_active();
  if (scene == "ended-tap-muse") {
    auto *target = lv_obj_get_child(screen, lv_obj_get_child_count(screen) - 1);
    lv_obj_send_event(target, LV_EVENT_CLICKED, nullptr);
    printf("%s: muse_requested=%d hidden=%d\n", scene.c_str(), board::muse_requested(),
           lv_obj_has_flag(target, LV_OBJ_FLAG_HIDDEN));
  }
  if (scene == "tap-muse" || scene == "tap-start") {
    // 最後建立的是「回 Muse」鈕，它前面那顆是「開始」。
    const uint32_t n = lv_obj_get_child_count(screen);
    auto *target = lv_obj_get_child(screen, scene == "tap-muse" ? n - 1 : n - 2);
    lv_obj_send_event(target, LV_EVENT_CLICKED, nullptr);
    const bool muse = board::muse_requested();
    printf("%s: muse_requested=%d second_read=%d started=%d stopped=%d hidden=%d\n", scene.c_str(), muse,
           board::muse_requested(), g_started, g_stopped, lv_obj_has_flag(target, LV_OBJ_FLAG_HIDDEN));
  }
  lv_obj_update_layout(screen);
  auto *shot = lv_snapshot_take(screen, LV_COLOR_FORMAT_RGB565);
  if (!shot) { fprintf(stderr, "snapshot failed\n"); return 1; }
  for (int y = 0; y < 466; ++y) memcpy(g_fb + y * 466, shot->data + y * shot->header.stride, 466 * 2);
  FILE *f = fopen(out, "wb"); fwrite(g_fb, 1, sizeof(g_fb), f); fclose(f);
  // 每個看得見的物件的位置，方便檢查有沒有超出圓形螢幕。
  for (uint32_t i = 0; i < lv_obj_get_child_count(screen); ++i) {
    auto *o = lv_obj_get_child(screen, i);
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) continue;
    lv_area_t a; lv_obj_get_coords(o, &a);
    printf("child %u: x %d..%d y %d..%d\n", (unsigned)i, (int)a.x1, (int)a.x2, (int)a.y1, (int)a.y2);
  }
  return 0;
}
