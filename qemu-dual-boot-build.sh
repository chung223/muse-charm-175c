#!/bin/bash
# 編「模擬器專用版」Muse（給 qemu-dual-boot-check.py 用）。跟正式版同一份程式、同一組設定，
# 只多套 qemu-dual-boot.sdkconfig。成品在 esp32/build-muse-waveshare-s3-175c-charm-qemu/，不要裝到板子上。
set -euo pipefail
ROOT=/Volumes/Dev/muse
export IDF_TOOLS_PATH=/Volumes/Dev/tools/espressif
. /Volumes/Dev/tools/esp-idf-v6.0.3/export.sh > /dev/null 2>&1
cd "$ROOT/muse-gadget-sdk/esp32"
REAL=build-muse-waveshare-s3-175c-charm
B=$REAL-qemu
# 跟正式版用同一串設定檔（從正式版的建置紀錄讀），最後加上模擬器專用的那一份
defaults=$(grep -m1 '^SDKCONFIG_DEFAULTS' $REAL/CMakeCache.txt | cut -d= -f2-)
[ -n "$defaults" ] || { echo "讀不到正式版的設定檔清單：先編正式版" >&2; exit 1; }
rm -rf managed_components dependencies.lock
mkdir -p $B
rm -f $B/sdkconfig
rc=0
idf.py -B $B -DIDF_TARGET=esp32s3 -DSDKCONFIG=$B/sdkconfig \
    -DSDKCONFIG_DEFAULTS="$defaults;$ROOT/qemu-dual-boot.sdkconfig" build > $B/build.log 2>&1 || rc=$?
rm -rf managed_components dependencies.lock
[ $rc -eq 0 ] || { tail -30 $B/build.log; echo "編譯失敗，完整紀錄在 $B/build.log" >&2; exit $rc; }
grep -E '^(CONFIG_ESPTOOLPY_FLASHMODE_DIO|CONFIG_MUSE_DUAL_BOOT|CONFIG_SECURE_SIGNED_ON_UPDATE|CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE)=' $B/sdkconfig
grep -E 'CONFIG_SPIRAM_XIP_FROM_PSRAM|CONFIG_GADGET_SDK_TOKEN=' $B/sdkconfig
ls -l $B/muse-gadget.bin | awk '{print $5, $9}'
