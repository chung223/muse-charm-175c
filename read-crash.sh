#!/bin/bash
# 板子當機過之後，接上 Mac mini 跑這支：把存在板子上的當機紀錄讀出來、翻成看得懂的呼叫位置。
# 只印在畫面上，不存檔（紀錄裡是當機當下的記憶體內容，可能含 Wi-Fi 密碼或通行碼，不要另存、不要貼到別處）。
# 要對得上：板子上裝的必須就是 build-muse-waveshare-s3-175c-charm 這份編出來的韌體（重編過就對不上）。
# 沒有當機紀錄時工具會說找不到，屬正常。還沒在實機上跑過。
set -euo pipefail

root=/Volumes/Dev/muse
elf="$root/muse-gadget-sdk/esp32/build-muse-waveshare-s3-175c-charm/muse-gadget.elf"
[ -f "$elf" ] || { echo "找不到 $elf" >&2; exit 1; }

ports=()
for p in /dev/cu.usbmodem* /dev/cu.usbserial* /dev/cu.wchusbserial*; do
    [ -e "$p" ] && ports+=("$p")
done
if [ "${#ports[@]}" -ne 1 ]; then
    echo "找到 ${#ports[@]} 個序列埠（要剛好 1 個）：${ports[*]:-無}" >&2
    exit 1
fi

export IDF_TOOLS_PATH=/Volumes/Dev/tools/espressif
set +u
# shellcheck disable=SC1091
. /Volumes/Dev/tools/esp-idf-v6.0.3/export.sh >/dev/null
set -u

# 劃分表在 0x10000（官方的位置，不是晶片工具預設的 0x8000）。
python -m esp_coredump --chip esp32s3 --port "${ports[0]}" info_corefile --parttable-off 0x10000 "$elf"
