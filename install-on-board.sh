#!/bin/bash
# 板子到貨、用 USB-C 接上 Mac mini 後跑這支：先備份原廠韌體，再裝新外觀版。
# 用法：install-on-board.sh [charm|charm4m|baseline]
#   charm    預設：新外觀，主程式空間 7.75 MB、當機紀錄存在板子上（partitions_muse_32mb.csv；紀錄用 read-crash.sh 讀）
#            雙系統：第二格（0x7E0000）若有 build-openai-slot.sh 編好的 OpenAI 即時語音，也一起裝；
#            沒有就只裝 Muse（設定頁的「切換到 OpenAI」會顯示「還沒安裝」）。
#   charm4m  退路：新外觀，官方原本的 4 MB 劃分
#   baseline 退路：沒有新外觀，4 MB 劃分
# 第一次安裝、或換成另一種版本時，會先把整顆清空再裝（配對與設定會清掉，要重新配對）；
# 同一種版本重裝不清空。
# 還沒在實機上跑過（寫的時候板子還沒到）。不含 SDK 通行碼，通行碼由使用者自己用官方網頁工具送進板子。
set -euo pipefail

which="${1:-charm}"
root=/Volumes/Dev/muse
case "$which" in
    charm)    fw="$root/muse-gadget-sdk/esp32/build-muse-waveshare-s3-175c-charm" ;;
    charm4m)  fw="$root/charm-4mb-1227/firmware" ;;
    baseline) fw="$root/baseline-1227/firmware" ;;
    *) echo "用法：$0 [charm|charm4m|baseline]" >&2; exit 2 ;;
esac
for f in flash_args bootloader/bootloader.bin partition_table/partition-table.bin ota_data_initial.bin muse-gadget.bin; do
    [ -f "$fw/$f" ] || { echo "找不到 $fw/$f" >&2; exit 1; }
done

# 找板子：只接受剛好一個 USB 序列埠，多個或沒有就停（不猜）。
ports=()
for p in /dev/cu.usbmodem* /dev/cu.usbserial* /dev/cu.wchusbserial*; do
    [ -e "$p" ] && ports+=("$p")
done
if [ "${#ports[@]}" -ne 1 ]; then
    echo "找到 ${#ports[@]} 個序列埠（要剛好 1 個）：${ports[*]:-無}" >&2
    echo "沒有的話：換一條能傳資料的線，或按住 BOOT 再插上。" >&2
    exit 1
fi
port="${ports[0]}"
echo "板子在 $port"

export IDF_TOOLS_PATH=/Volumes/Dev/tools/espressif
set +u
# shellcheck disable=SC1091
. /Volumes/Dev/tools/esp-idf-v6.0.3/export.sh >/dev/null
set -u

# 確認真的是這塊板子的晶片（ESP32-S3、32 MB），不是就停。
# 中間幾步都不讓板子重開機（--after no-reset）：重開後序列埠可能換名字，下一步會找不到。
info="$(python -m esptool --port "$port" --after no-reset flash-id 2>&1)" || { echo "$info" >&2; exit 1; }
echo "$info" | grep -q "ESP32-S3" || { echo "不是 ESP32-S3，停：" >&2; echo "$info" >&2; exit 1; }
echo "$info" | grep -q "32MB" || { echo "快閃記憶體不是 32 MB，停：" >&2; echo "$info" >&2; exit 1; }

# 備份原廠韌體（整顆 32 MB，約 6～10 分鐘）。已經有就不重做、不覆蓋。
# 檔名帶上這塊板子的序號（MAC），換一塊板子時不會誤用上一塊的備份與紀錄；讀不到序號就用不帶序號的檔名。
mac="$(echo "$info" | grep -ioE '([0-9a-f]{2}:){5}[0-9a-f]{2}' | head -1 | tr -d ':' | tr 'A-F' 'a-f' || true)"
backup_dir="$root/factory-backup"
backup="$backup_dir/waveshare-175c-factory${mac:+-$mac}.bin"
mkdir -p "$backup_dir"
if [ -s "$backup" ] && [ "$(stat -f %z "$backup")" -eq 33554432 ]; then
    echo "原廠備份已經有了：$backup"
else
    echo "備份原廠韌體到 $backup …"
    python -m esptool --port "$port" -b 921600 --after no-reset read-flash 0 0x2000000 "$backup.part"
    [ "$(stat -f %z "$backup.part")" -eq 33554432 ] || { echo "備份大小不對，停" >&2; exit 1; }
    mv "$backup.part" "$backup"
    shasum -a 256 "$backup" > "$backup.sha256"
fi

# 板子上現在是什麼：原廠的東西、或另一種劃分的版本，資料區的位置都不一樣，先整顆清空。
marker="$backup_dir/installed-variant${mac:+-$mac}"
last="$(cat "$marker" 2>/dev/null || true)"
if [ "$last" != "$which" ]; then
    echo "板子上是「${last:-原廠}」，要裝「$which」：先整顆清空（配對與設定會清掉）…"
    python -m esptool --chip esp32s3 --port "$port" -b 460800 --after no-reset erase-flash
fi

# 第二格（只有 charm 版的劃分有）：先裝它、不重開機，再裝 Muse。
if [ "$which" = charm ]; then
    slot2="$root/openai-live-work/build-175c/live_waveshare_round.signed.bin"
    kind="$(cat "$root/openai-live-work/build-175c/key-kind" 2>/dev/null || true)"
    if [ -s "$slot2" ] && [ -n "$kind" ] && [ "$(stat -f %z "$slot2")" -le $((0x7C0000)) ]; then
        echo "安裝第二格：OpenAI 即時語音（${kind/placeholder/假金鑰，只能測切換}）…"
        python -m esptool --chip esp32s3 --port "$port" -b 460800 \
            --before default-reset --after no-reset write-flash 0x7E0000 "$slot2"
    else
        echo "沒有編好的第二格（先跑 build-openai-slot.sh）：這次只裝 Muse。"
    fi
fi

echo "安裝 $which 版 …"
(cd "$fw" && python -m esptool --chip esp32s3 --port "$port" -b 460800 \
    --before default-reset --after hard-reset write-flash "@flash_args")
printf '%s\n' "$which" > "$marker"
echo "裝好了（$which）。板子會自己重開機。"
