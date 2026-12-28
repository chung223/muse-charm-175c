#!/bin/bash
# 在電腦上畫出 OpenAI 第二格的畫面（跑的是真正的 main/View.cpp，螢幕與連線狀態是假的）。
# 先要有 build-openai-slot.sh 編過一次（要它的 LVGL 設定與中日文字型檔）。
# 用法：build.sh            編好並拍全部畫面到 out/
# 場景：idle wifi connecting failed talk talk2 translate ended unknown；tap-muse、tap-start、ended-tap-muse 是模擬點按鈕
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root=/Volumes/Dev/muse
ex="$root/openai-live-esp32/examples"
lv="$ex/waveshare_round_175c/managed_components/lvgl__lvgl"
work="$root/openai-live-work/build-175c"
mkdir -p "$here/obj" "$here/out"
# 板子上的 LVGL 設定，只把作業系統換成「無」
{ echo "#pragma once"; echo "#define IRAM_ATTR"
  grep "^#define CONFIG_LV_" "$work/config/sdkconfig.h" | grep -v "FREERTOS\|CONFIG_LV_USE_OS \|CONFIG_LV_OS_"
  echo "#define CONFIG_LV_OS_NONE 1"; echo "#define CONFIG_LV_USE_OS 0"; } > "$here/stub/oai_lvconf.h"
printf '    .section __DATA,__const\n    .globl __binary_live_cjk_bin_start\n__binary_live_cjk_bin_start:\n    .incbin "%s"\n' "$work/esp-idf/main/live_cjk.bin" > "$here/cjk.S"
inc=(-I"$here/stub" -I"$lv" -I"$lv/include" -I"$lv/include/lvgl")
def='-DLV_CONF_KCONFIG_EXTERNAL_INCLUDE="oai_lvconf.h"'
{ find "$lv/src" -name "*.c"; for n in 16 18 22 28; do echo "$ex/common/fonts/live_font_$n.c"; done; } | while read -r f; do
    o="$here/obj/$(echo "$f" | md5 -q).o"
    [ -f "$o" ] || clang -O1 -w "$def" "${inc[@]}" -c "$f" -o "$o"
done
clang++ -std=c++20 -O1 -w "$def" -DLIVE_CJK_SIZE=28 -DLIVE_CJK_BITS=2 "${inc[@]}" \
    -I"$ex/waveshare_round_175c/main" -I"$ex/common" -I"$ex/common/fonts" -I"$root/openai-live-esp32/components/live_esp32/include" \
    "$ex/waveshare_round_175c/main/View.cpp" "$here/host.cpp" "$here/cjk.S" "$here"/obj/*.o -o "$here/oai_view"
for s in idle wifi connecting failed talk talk2 translate ended unknown; do
    "$here/oai_view" "$s" "$here/out/$s.rgb565" > "$here/out/$s.txt"
    python3 "$here/to_png.py" "$here/out/$s.rgb565" "$here/out/$s.png"
done
for s in tap-muse tap-start ended-tap-muse; do "$here/oai_view" "$s" "$here/out/tap.rgb565" | head -1; done
