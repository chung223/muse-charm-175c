#include "Board.hpp"
#include "driver/usb_serial_jtag.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "live_voice_secrets.h"
#include "esp_system.h"
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/time.h>

namespace {
constexpr const char *TAG = "RoundLive";
void command(const char *line) {
  esp_err_t result = ESP_OK;
  if (!strcmp(line, "live start"))
    result = board::wifi_ready() ? live_esp32_start() : ESP_ERR_INVALID_STATE;
  else if (!strcmp(line, "live stop"))
    live_esp32_stop();
  else if (!strcmp(line, "live mute"))
    live_esp32_mute(true);
  else if (!strcmp(line, "live unmute"))
    live_esp32_mute(false);
  else if (!strcmp(line, "live audio-test"))
    result = live_esp32_audio_test();
  else if (!strcmp(line, "live jitter-test"))
    result = live_esp32_jitter_test();
  else if (!strcmp(line, "live burst-test"))
    result = live_esp32_burst_test();
  else if (!strcmp(line, "live peer-test"))
    result = live_esp32_peer_test();
  else if (!strcmp(line, "live timing"))
    live_esp32_log_startup();
  else if (!strcmp(line, "live diagnostics"))
    live_esp32_log_diagnostics();
  else if (!strcmp(line, "live screenshot"))
    result = board::view_snapshot();
  else if (!strcmp(line, "live muse"))
    esp_restart(); // as the idle screen's Muse button
  else if (!strcmp(line, "live wifi-next"))
    board::wifi_next();
  else if (!strcmp(line, "live status")) {
    live_esp32_status_t state{};
    live_esp32_status(&state);
    ESP_LOGI(TAG,
             "busy=%d active=%d status=%s session=%s tx=%lu rx=%lu mic=%lu "
             "played=%lu txdrop=%lu rxdrop=%lu starvation=%lu rebuffer=%lu",
             state.busy, state.active, state.status, state.session_id,
             (unsigned long)state.sent_packets,
             (unsigned long)state.received_packets,
             (unsigned long)state.mic_peak, (unsigned long)state.played_samples,
             (unsigned long)state.tx_queue_drops,
             (unsigned long)state.rx_queue_drops,
             (unsigned long)state.speaker_dma_empty_events,
             (unsigned long)state.playout_rebuffers);
    board::wifi_status();
  } else {
    ESP_LOGW(TAG, "Unknown command");
    return;
  }
  if (result != ESP_OK)
    ESP_LOGW(TAG, "Command failed: %s", esp_err_to_name(result));
}
} // namespace
extern "C" void app_main() {
  // This app is the second of two on the board: Muse's firmware is in the
  // other app slot and the NVS partition holds its pairing and settings. So
  // NVS is never opened here, let alone erased (Wi-Fi and PHY calibration
  // are kept off it in sdkconfig.defaults; Wi-Fi profiles are built in).
  // Seed TLS time conservatively from this build, then refine it with SNTP.
  // Certificate chain, hostname, and validity checks remain enabled.
  setenv("TZ", "UTC0", 1);
  tzset();
  struct tm built{};
  char timestamp[64];
  const auto *description = esp_app_get_description();
  snprintf(timestamp, sizeof(timestamp), "%s %s", description->date,
           description->time);
  if (strptime(timestamp, "%b %d %Y %H:%M:%S", &built)) {
    const time_t lower_bound = mktime(&built);
    if (time(nullptr) < lower_bound) {
      timeval now{lower_bound, 0};
      settimeofday(&now, nullptr);
    }
  }
  board::audio_init();
  static live_esp32_config_t config{};
  config.api_key = LIVE_API_KEY;
  config.model = LIVE_MODEL;
  config.wake_on_speech = true;
  config.idle_timeout_s = 30;
  config.responses_model = LIVE_RESPONSES_MODEL;
  config.responses_service_tier = "priority";
  config.responses_web_search = true;
  config.instructions =
      "You are a friendly voice assistant on a small round handheld device. "
      "By default speak Traditional Chinese as used in Taiwan, never "
      "Simplified Chinese or mainland wording, and keep answers brief and "
      "conversational. Interpreter mode: when the user asks you to translate "
      "or interpret between two languages, act as an interpreter until told "
      "to stop. For each utterance you hear in one of the two languages, say "
      "only its translation into the other, in natural spoken style, with no "
      "commentary and without answering it yourself. If you could not make "
      "out what was said, ask briefly in the speaker's language. Delegate "
      "requests for current information and internet lookups to your "
      "backend, which can search the web. Wait for its findings before "
      "stating results.";
  config.responses_instructions =
      "Use web search for questions needing current information. Keep spoken "
      "replies concise.";
  config.audio_open = board::audio_open;
  config.audio_close = board::audio_close;
  config.read = board::audio_read;
  config.write = board::audio_write;
  config.output_starvations = board::audio_starvations;
  ESP_ERROR_CHECK(live_esp32_init(&config));
  board::view_init();
  board::wifi_init();
  live_esp32_preconnect(true);
  usb_serial_jtag_driver_config_t usb = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
  ESP_LOGI(TAG, "Waveshare AMOLED 1.75 Live Voice ready; USB live "
                "status/start/stop/audio-test/jitter-test/diagnostics");
  char line[96];
  size_t used = 0;
  bool discard = false;
  for (;;) {
    char input[64];
    if (board::muse_requested()) {
      // Muse's bootloader starts this slot once and rolls back on the reset
      // after it, so a restart is the way back; nothing is written here.
      live_esp32_stop();
      ESP_LOGI(TAG, "Back to Muse");
      vTaskDelay(pdMS_TO_TICKS(300));
      esp_restart();
    }
    int n = usb_serial_jtag_read_bytes(input, sizeof(input), pdMS_TO_TICKS(50));
    for (int i = 0; i < n; ++i) {
      if (input[i] == '\r')
        continue;
      if (input[i] == '\n') {
        line[used] = 0;
        if (!discard && used)
          command(line);
        used = 0;
        discard = false;
      } else if (used + 1 < sizeof(line) && !discard) {
        line[used++] = input[i];
      } else {
        discard = true;
      }
    }
  }
}
