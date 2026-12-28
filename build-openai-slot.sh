#!/bin/bash
# 編「第二格」：OpenAI 即時語音（給雙系統用，Muse 設定頁最下面「切換到 OpenAI」會啟動它）。
# 用法：build-openai-slot.sh
#
# 金鑰與 Wi-Fi 由使用者自己放（不要貼進聊天、不要放進任何 repo）：
#   ~/.config/openai-live-esp32/api-key    一行，OpenAI 的 API 金鑰
#   ~/.config/openai-live-esp32/wifi.json  {"networks":[{"ssid":"名稱","password":"密碼"}]}，最多 8 組（家裡、手機熱點…）
# 兩個檔都在就用真的；缺任何一個就用假值：編得出來、可以測「切過去再切回來」，但連不上 OpenAI。
#
# 產出：/Volumes/Dev/muse/openai-live-work/build-175c/live_waveshare_round.signed.bin
#       （用 Muse 原始碼附的開發簽章金鑰簽過：Muse 切換前會驗簽章）
# 注意：用真金鑰編出來的韌體與 openai-live-work/ 整個資料夾都含金鑰，不可外流。
# 還沒在實機上跑過（寫的時候板子還沒到）。
set -euo pipefail

root=/Volumes/Dev/muse
src="$root/openai-live-esp32"
work="$root/openai-live-work"
out="$work/build-175c"
conf="$HOME/.config/openai-live-esp32"
sign_key="$root/muse-gadget-sdk/esp32/dev_signing_key.pem"
slot_size=$((0x7C0000))   # partitions_muse_32mb.csv 的 ota_1

if [ -s "$conf/api-key" ] && [ -s "$conf/wifi.json" ]; then
    kind=real
    key_file="$conf/api-key"; wifi_file="$conf/wifi.json"
    chmod 600 "$key_file" "$wifi_file"
    echo "用 $conf 裡的金鑰與 Wi-Fi（內容不會印出來）"
else
    kind=placeholder
    key_file="$work/input/api-key"; wifi_file="$work/input/wifi.json"
    [ -s "$key_file" ] && [ -s "$wifi_file" ] || { echo "找不到假值檔 $work/input/" >&2; exit 1; }
    echo "沒有 $conf/api-key 或 wifi.json：用假值編（可測切換，連不上 OpenAI）"
fi

export IDF_TOOLS_PATH=/Volumes/Dev/tools/espressif
set +u
# shellcheck disable=SC1091
. /Volumes/Dev/tools/esp-idf-v5.5.6/export.sh >/dev/null
set -u

# 先拿掉上一次的成品：這次要是編到一半失敗，安裝腳本才不會把舊的當新的裝上去。
bin="$out/live_waveshare_round.bin"
signed="$out/live_waveshare_round.signed.bin"
rm -f "$signed" "$out/key-kind"

cd "$src"
umask 077
python tools/prepare_waveshare_round.py --cache "$work/cache" --key-file "$key_file" --wifi-file "$wifi_file" >/dev/null
export LIVE_VOICE_PRIVATE_DIR="$work/cache/private" LIVE_PEER_DEPS_DIR="$work/cache/vendor/peer"
idf.py -C examples/waveshare_round_175c -B "$out" build > "$work/build-175c.log" 2>&1 \
    || { echo "編譯失敗，看 $work/build-175c.log" >&2; exit 1; }

python -m espsecure sign_data --version 2 --keyfile "$sign_key" --output "$signed" "$bin" >/dev/null
python -m espsecure verify_signature --version 2 --keyfile "$sign_key" "$signed" >/dev/null \
    || { echo "簽章驗不過" >&2; rm -f "$signed"; exit 1; }
size=$(stat -f %z "$signed")
[ "$size" -le "$slot_size" ] || { echo "太大：$size > $slot_size" >&2; rm -f "$signed"; exit 1; }
printf '%s\n' "$kind" > "$out/key-kind"
echo "編好了（$kind）：$signed，$size bytes／上限 $slot_size"
