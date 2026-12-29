# muse-charm-175c

把 **Waveshare ESP32-S3-Touch-AMOLED-1.75C**（466×466 圓形 AMOLED 小板子）做成隨身的 Muse 裝置：繁體中文介面、放大的角色與字幕、Muse 的回答用 OpenAI 的語音唸出來，再加第二套系統（OpenAI 即時語音），在設定頁就能切換。

非官方的個人專案，跟 Meta、OpenAI、Waveshare 都沒有關係。

> **目前狀態（2026-12-28 晚）：已裝到一塊實體板子上。** 開機、螢幕、觸控、Wi-Fi、配對、按住講話、中文字幕、人物動畫、語音回覆都實際用過。「切換到 OpenAI」與第二套系統的通話還沒在實機試。只在一塊板子上試過，要照著做請自己承擔風險，先看下面「驗過什麼、沒驗過什麼」。

## 這裡有什麼

| 路徑 | 內容 |
|---|---|
| `muse-gadget-sdk/` | [meta/muse-gadget-sdk](https://github.com/meta/muse-gadget-sdk) 在 `c32fbfae` 的內容，加上這個專案的修改（見「改了哪些檔案」） |
| `openai-live-esp32/` | [openai/openai-live-esp32](https://github.com/openai/openai-live-esp32) 在 `4d7aacd` 的內容，加上新範例 `examples/waveshare_round_175c/` |
| `install-on-board.sh` | 備份原廠韌體 → 清空 → 裝兩套系統 |
| `build-openai-slot.sh` | 編第二套系統並簽章 |
| `update-avatar-motion.sh` | 把手機上的 Muse 人物動畫裝進板子 |
| `read-crash.sh` | 讀板子上的當機紀錄 |
| `qemu-dual-boot-check.py`、`qemu-dual-boot-build.sh`、`qemu-dual-boot.sdkconfig` | 在晶片模擬器上驗「切過去、再切回來」；結果在 `qemu-dual-boot-result-1228.txt` |
| `openai-view-sim/` | 在電腦上畫出第二套系統的畫面 |
| `preview/` | 模擬器截圖 |
| `publish-export.sh` | 從工作資料夾挑出可以公開的檔案 |

兩份上游程式各自的授權與聲明都留在它們的資料夾裡（都是 Apache-2.0）。上游的 commit 寫在各自的 `UPSTREAM_COMMIT`。

## 做了什麼

**Muse 這一套（第一格，預設開機）**

- 新外觀（`CONFIG_MUSE_CHARM_LOOK`）：角色從 320 放大到 448 像素、回覆字幕放大成 32 級三行、低彩度配色。
- 繁體中文：選單與字幕，外加 7,652 個次常用字，少見的字不會變成方框。
- 32 MB 儲存空間重新劃分：每套系統 7.75 MB，另有當機紀錄區。
- 設定頁最下面多一列「切換到 OpenAI」（點兩次才會切）。
- 人物會動：開了官方的實驗功能 `CONFIG_MUSE_AVATAR_ANIMATIONS`。
- 關掉自動更新：更新會把第二套系統蓋掉。
- 回答會出聲（`CONFIG_MUSE_TTS_OPENAI`）：Muse 給裝置的回覆只有文字，官方韌體在「講話中」播的是靜音。這裡接上官方留的 `muse_tts.h` 接口，把每則回覆送到 OpenAI 的語音合成（`/v1/audio/speech`），MP3 交給原本的解碼與播放流程，字幕跟著聲音走。聲音、語氣在 `devices/sdkconfig.muse-charm` 改。實測放開按鍵到出聲約 5 秒。按下講話鍵時會先跟 OpenAI 建好連線，回覆一到就直接送出（這一步省了多少還沒量）。
- 只把程式搬進 PSRAM：官方設定會把整份韌體（這裡是 7.3 MB）搬進 8 MB 的 PSRAM，實機上只剩 35 KB，通話功能配不到記憶體。改成只搬程式（2.2 MB），字型等唯讀資料留在 flash，剩 3 MB 以上。
- 點一下開始錄、再點一下送出（`CONFIG_MUSE_VOICE_NOTE_TOGGLE`）：不用一直按著。這個官方選項跟即時通話不能同時開，所以把即時通話關了（反正帳號上是 404）。單次最長 15 秒。
- 螢幕方向（`CONFIG_MUSE_SCREEN_ROTATION`）：設定 > 顯示 > 方向，直立、90°、180°、270° 或自動。第一次用「自動」要先把板子拿直、點「設為直立」校正，不然方向會差 90 度。`CONFIG_MUSE_ROTATION_TILT_MG` 是要斜多少才轉，官方 550（約 33 度），這裡設 260（約 15 度），斜放在手心看也會轉。
- 航班雷達小程式（`CONFIG_MUSE_FLIGHTS` 加上 `apps/flights/`）：官方的小程式不能自己上網，所以韌體多一個給小程式讀的裝置 `flights`，有小程式在讀時每 8 秒向 [adsb.lol](https://adsb.lol)（免費、不用金鑰）問一次指定位置附近的飛機；小程式把它畫成雷達，點一下換下一架，往下滑離開。位置用 USB 序列埠設定：`>flights.at=緯度,經度,公里`。板子上要先在設定打開「執行小程式」。
- 小程式要 PSRAM 剩 2 MB 才開得起來，所以語音的緩衝從 512 KB 縮成 256 KB。

**OpenAI 這一套（第二格）**

- 中文介面：開始、停止、回到 Muse 三顆按鈕，他講的話與回答以字幕顯示。
- 預設用繁體中文回答，說要翻譯就當口譯。
- 完全不碰 Muse 的配對與設定（不使用 NVS）。

**兩套怎麼切換**

Muse 把開機紀錄寫成「下次開第二格、只開一次」。第二套系統從不把自己標成有效，所以之後任何一次重開機、斷電，開機程式都會退回 Muse。Muse 永遠是預設。

## 驗過什麼、沒驗過什麼

在一塊實體板子上用過（2026-12-28）：

- `install-on-board.sh` 的流程：備份原廠韌體、清空、裝兩格、開機。
- 螢幕、觸控、麥克風、喇叭、Wi-Fi、用 Muse App 配對。
- 按住講話：錄音、Muse 的文字回覆、繁中字幕、OpenAI 語音唸出回覆。
- 「我的 Muse」人物與動畫包（官方 `tools/muse/avatar_clips.py` 的 export → convert → install）。
- 航班雷達：裝進板子、抓到 13 架、畫面正常。
- 回覆出聲的加速：按下講話鍵先連線，加上回覆的第一句一到齊就先要語音（`muse_tts_openai_ahead`）。量到一輪單句回覆，文字到齊到出聲 0.9 秒（原本約 3 秒）。Muse 自己想答案的時間不在這裡面。
- 螢幕自動旋轉：校正直立後四個方向都對，傾斜門檻 260 不會亂轉。
- 換人物後自動同步：內部記憶體要剩 48 KB 以上同步才會動工。關掉即時通話後要自己開 `CONFIG_MUSE_STATIC_BUFFERS_IN_PSRAM`，不然只剩 35 KB、人物永遠不更新；開了之後是 58 KB。之後再加功能，看開機紀錄 `hb` 那行的 `int=` 有沒有掉到 48K 以下。

裝進板子、開機沒有錯誤，但還沒實際試用：

- 點一下錄再點一下送。
- 長回覆分兩段接著唸（第一句先唸、其餘接上）的接縫，以及唸到一半按講話鍵打斷。

只在電腦上驗過：

- 兩套都編得過：Muse 7,278,592 bytes、OpenAI 6,352,896 bytes（每格上限 8,126,464）。
- Muse 的畫面用官方模擬器截圖檢查；官方模擬器測試 106 項通過。
- OpenAI 的畫面用 `openai-view-sim/` 畫出 9 個場景，圓形螢幕外沒有東西被切掉。
- 切換流程用晶片模擬器實跑，結果見下一節。

還沒在實機試：

- 設定頁的「切換到 OpenAI」、第二套系統的通話、`read-crash.sh`、`update-avatar-motion.sh`。

已知不是這個專案能解的：

- Muse 的即時通話在我的帳號回 HTTP 404，是帳號端沒開放（上游 issue #310），這一版已經把它關掉。要開回來，把 `devices/sdkconfig.muse-charm` 最後那兩行拿掉。
- 沒放 OpenAI 金鑰時，回覆只有字幕、沒有聲音，這是官方韌體原本的行為（上游 issue #243）。

## 晶片模擬器（QEMU）驗切換

`qemu-dual-boot-check.py` 分兩部分：

1. 用要裝到板子上的原檔（開機程式、Muse、OpenAI），看開機程式選哪一格。
2. 第一格換成「模擬器專用版」Muse（同一份程式，只把讀儲存晶片的模式換成模擬器會的），開機程式與 OpenAI 仍是原檔，把「Muse 驗簽章並寫下切換 → 開進 OpenAI → 重開回 Muse」連跑兩輪，再加一個「第二格沒簽章應該被拒絕」的對照。

2026-12-28 的結果（完整輸出在 `qemu-dual-boot-result-1228.txt`），九項都過：

| | 情況 | 結果 |
|---|---|---|
| A | 全新板子（開機紀錄是空的） | 開機程式選第一格，Muse 開始執行 |
| B | 紀錄指向第二格 | 開機程式選第二格，OpenAI 跑到主程式（它是用 ESP-IDF 5.5.6 編的，由 6.0.3 的開機程式啟動） |
| C | 第二格的紀錄已作廢 | 開機程式回第一格，Muse 開始執行 |
| 1 | Muse 執行切換 | 驗過第二格的簽章（`Signature verified successfully!`），寫下「第二格、新的」 |
| 2 | 重開機 | 開機程式把紀錄改成「待確認」，OpenAI 跑到主程式 |
| 3 | 再重開機 | 開機程式把紀錄改成「作廢」，回到 Muse；接著再切一次也成功 |
| 4 | 重開機 | 又進 OpenAI |
| 5 | 再重開機 | 又回 Muse |
| 6 | 對照：第二格沒簽章 | Muse 拒絕切換（`ESP_ERR_OTA_VALIDATE_FAILED`），沒有寫下紀錄 |

A、C 的 Muse 原檔只跑到「開始執行」，原因是下面第一個限制。

模擬器有三個限制，腳本開頭有完整說明：

- 它不會板子用的「四線快速讀取」，讀回來的資料會錯開 2 個位元組，原檔的 Muse 會誤以為自己沒簽章而停下（官方 `tools/qemu_wg1200_boot.py` 記載了同一個現象）。所以第二部分才要另外編一份。
- 晶片內建的寫入程式在模擬器裡會卡住。開機程式要改寫開機紀錄時，由除錯器攔下它要寫的內容，再原樣寫進映像檔。
- 沒有觸控螢幕，所以「按下切換」是用除錯器直接執行那顆按鈕背後的函式。

## 怎麼編

最上層腳本裡的路徑是寫死的（`/Volumes/Dev/muse`、`/Volumes/Dev/tools/...`），換電腦要自己改。

- Muse：ESP-IDF v6.0.3，在 `muse-gadget-sdk/esp32/` 底下 `MUSE_CHARM=1 tools/muse/board.sh build s3`。
- OpenAI：ESP-IDF v5.5.6，跑 `build-openai-slot.sh`。

## 金鑰與個人資料

這個 repo 裡沒有任何真的金鑰，也不要放進來：

- Muse SDK 通行碼用官方網頁送進板子，不寫進韌體。
- 第二套系統（OpenAI 即時語音）的金鑰與 Wi-Fi 密碼放在自己電腦的 `~/.config/openai-live-esp32/`，編譯時才讀；編出來的韌體裡有金鑰，不要公開。
- 語音回覆用的 OpenAI 金鑰不編進韌體：裝好後從 USB 序列埠送一行 `>tts.key=sk-...`，板子存在 NVS，回 `@tts ok`；`>tts` 可以查有沒有存（只回長度）。NVS 沒有加密，拿到板子的人讀得出來，請用專門給這塊板子、設了用量上限的金鑰。
- `dev_signing_key.pem` 是上游公開的開發用簽章金鑰，不是機密，也不提供任何保護。

## 改了哪些檔案

相對上游：

修改：

- `muse-gadget-sdk/esp32/components/muse/CMakeLists.txt`
- `muse-gadget-sdk/esp32/components/muse/Kconfig`
- `muse-gadget-sdk/esp32/components/muse/muse_app.c`
- `muse-gadget-sdk/esp32/components/muse/muse_call.c`
- `muse-gadget-sdk/esp32/components/muse/muse_chat_session.cpp`
- `muse-gadget-sdk/esp32/components/muse/muse_home.c`
- `muse-gadget-sdk/esp32/components/muse/muse_icons.c`
- `muse-gadget-sdk/esp32/components/muse/muse_icons.h`
- `muse-gadget-sdk/esp32/components/muse/muse_input.c`
- `muse-gadget-sdk/esp32/components/muse/muse_keypad.c`
- `muse-gadget-sdk/esp32/components/muse/muse_lang.c`
- `muse-gadget-sdk/esp32/components/muse/muse_lang.h`
- `muse-gadget-sdk/esp32/components/muse/muse_latest_reply.c`
- `muse-gadget-sdk/esp32/components/muse/muse_menu.c`
- `muse-gadget-sdk/esp32/components/muse/muse_options_ui.c`
- `muse-gadget-sdk/esp32/components/muse/muse_passcode_ui.c`
- `muse-gadget-sdk/esp32/components/muse/muse_settings_ui.c`
- `muse-gadget-sdk/esp32/components/muse/muse_subs.c`
- `muse-gadget-sdk/esp32/components/muse/muse_turn_dot.c`
- `muse-gadget-sdk/esp32/components/muse/muse_ui.c`
- `muse-gadget-sdk/esp32/components/muse/muse_video.c`
- `muse-gadget-sdk/esp32/simulator/CMakeLists.txt`
- `muse-gadget-sdk/esp32/simulator/src/sim_stubs.c`
- `muse-gadget-sdk/esp32/tests/test_muse_lang.py`
- `muse-gadget-sdk/esp32/tools/muse/avatar.py`
- `muse-gadget-sdk/esp32/tools/muse/board.sh`

新增：

- `muse-gadget-sdk/esp32/components/muse/fonts/muse_font_zhtw_20.c`
- `muse-gadget-sdk/esp32/components/muse/fonts/muse_font_zhtw_more_16.c`
- `muse-gadget-sdk/esp32/components/muse/fonts/muse_font_zhtw_reply_32.c`
- `muse-gadget-sdk/esp32/components/muse/fonts/muse_font_zhtw_reply_more_32.c`
- `muse-gadget-sdk/esp32/components/muse/muse_dual_boot.c`
- `muse-gadget-sdk/esp32/components/muse/muse_dual_boot.h`
- `muse-gadget-sdk/esp32/components/muse/muse_look.h`
- `muse-gadget-sdk/esp32/components/muse/muse_look_avatar.cmake`
- `muse-gadget-sdk/esp32/components/muse/muse_look_lvgl.h`
- `apps/flights/`（航班雷達小程式的原始碼與編好的 `app.wasm`）
- `muse-gadget-sdk/esp32/components/muse/muse_flights.c`
- `muse-gadget-sdk/esp32/components/muse/muse_flights.h`
- `muse-gadget-sdk/esp32/components/muse/muse_tts_openai.c`
- `muse-gadget-sdk/esp32/components/muse/muse_tts_openai.h`
- `muse-gadget-sdk/esp32/devices/sdkconfig.muse-charm`
- `muse-gadget-sdk/esp32/partitions_muse_32mb.csv`
- `muse-gadget-sdk/esp32/tools/muse/gen_zhtw_menu_font.sh`
- `muse-gadget-sdk/esp32/tools/muse/gen_zhtw_more_fonts.sh`
- `muse-gadget-sdk/esp32/tools/muse/gen_zhtw_reply_font.sh`
- `muse-gadget-sdk/esp32/tools/muse/gen_zhtw_tables.py`
- `openai-live-esp32/examples/waveshare_round_175c/`

新增的檔案沿用上游的檔頭格式（上游的測試會檢查檔頭），但內容是這個專案寫的，不是上游的程式。中文字型是 Noto Sans TC 的子集，授權為 SIL OFL 1.1。

## 授權

Apache License 2.0，見 `LICENSE`。兩份上游程式的授權見各自的資料夾。
