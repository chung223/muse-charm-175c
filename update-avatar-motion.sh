#!/bin/bash
# 讓「我的 Muse」人物會動：把你手機上那隻人物的動畫從板子匯出、轉成板子播得動的格式、再裝回板子。
# 這是官方的實驗功能（esp32/docs/avatar-sources.md），這支只是把官方三個步驟串起來。
#
# 先要：板子裝好 charm 版韌體、已配對、板子上「設定 > 頭像 > 來源」選了「我的 Muse」、用 USB 接著這台 Mac。
# 什麼時候要再跑一次：人物換了（改名、換造型）之後，舊動畫會自動失效、退回靜態圖，重跑這支就會動回來。
# 會動的只有「待命」「開機」「工作中」三種；講話、聆聽時是靜態圖加一點縮放回饋（官方就是這樣）。
#
# 用法：update-avatar-motion.sh [邊長] [每秒格數] [畫質]
#   預設 192 20 20：官方在這塊板子上量過最順的組合。想更清楚可試 224 20 24，但會比較不順。
# 匯出的影片是你的個人素材，放在 /Volumes/Dev/muse/avatar-clips/（不在原始碼資料夾裡，不要放進 repo 或傳給別人）。
# 還沒在實機上跑過（寫的時候板子還沒到）。
set -euo pipefail

edge="${1:-192}"; fps="${2:-20}"; crf="${3:-20}"
root=/Volumes/Dev/muse
sdk="$root/muse-gadget-sdk/esp32"
clips="$root/avatar-clips"

command -v ffmpeg >/dev/null || { echo "找不到 ffmpeg" >&2; exit 1; }
ffmpeg -hide_banner -encoders 2>/dev/null | grep -q libx264 || { echo "這份 ffmpeg 沒有 libx264，轉不了" >&2; exit 1; }

# 找板子：只接受剛好一個 USB 序列埠，多個或沒有就停（不猜）。
ports=()
for p in /dev/cu.usbmodem* /dev/cu.usbserial* /dev/cu.wchusbserial*; do
    [ -e "$p" ] && ports+=("$p")
done
if [ "${#ports[@]}" -ne 1 ]; then
    echo "找到 ${#ports[@]} 個序列埠（要剛好 1 個）：${ports[*]:-無}" >&2
    exit 1
fi
port="${ports[0]}"
echo "板子在 $port"

export IDF_TOOLS_PATH=/Volumes/Dev/tools/espressif
set +u
# shellcheck disable=SC1091
. /Volumes/Dev/tools/esp-idf-v6.0.3/export.sh >/dev/null   # 借它的 Python（有 pyserial）
set -u

umask 077
mkdir -p "$clips"
pack="$clips/muse-motion-${edge}px-${fps}fps.mav"
cd "$sdk"
echo "1/3 從板子匯出人物動畫 …"
python tools/muse/avatar_clips.py export --port "$port" --directory "$clips" --clips idle waking working
echo "2/3 轉檔（${edge} 像素、每秒 ${fps} 格、畫質 ${crf}）…"
python tools/muse/avatar_clips.py convert --directory "$clips" --output "$pack" --edge "$edge" --fps "$fps" --crf "$crf" --clips idle waking working
echo "3/3 裝回板子 …"
python tools/muse/avatar_clips.py install --port "$port" "$pack"
echo "裝好了：$pack（$(stat -f %z "$pack") bytes）。回到主畫面，人物待命時應該會動。"
