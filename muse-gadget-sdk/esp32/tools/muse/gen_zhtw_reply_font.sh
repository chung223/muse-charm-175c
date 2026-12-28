#!/bin/sh
# Copyright (c) Meta Platforms, Inc. and affiliates.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# Regenerates components/muse/fonts/muse_font_zhtw_reply_32.c: Noto Sans TC
# Medium at 32 px for a reply's letters in the Charm look
# (CONFIG_MUSE_CHARM_REPLY_FONT_32), which without it draws the 16 px caption
# font at twice the size. The letters are gen_cjk_noto_tc_font.sh's (the CJK
# punctuation, kana and bopomofo, the fullwidth forms and Big5's 5401 level 1
# hanzi) and ASCII, so a reply's Latin letters and digits are the same face
# with no second font behind them. 2 bpp (four grey levels, about 1.4 MB of
# flash): on a 376 PPI panel its edges read as smooth as 4 bpp's, which is
# twice the size (BPP=4 to compare). Either way it needs an app slot larger
# than 4 MB (partitions_muse_32mb.csv). Needs curl, shasum, python3 and npx.
set -eu

HERE="$(cd "$(dirname "$0")/../.." && pwd)"
PX=32
BPP="${BPP:-2}"
OUT="${OUT:-$HERE/components/muse/fonts/muse_font_zhtw_reply_$PX.c}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# Noto Sans TC Medium 2.004, the file gen_cjk_noto_tc_font.sh takes, from the
# same noto-cjk commit; anything else that comes back stops the script.
COMMIT=f8d157532fbfaeda587e826d4cd5b21a49186f7c
SHA256=bf206dca0975779bac71cb49a037a364156ca98a0c431b1b7d6b29fb8952ac7e
curl -fsSL -o "$TMP/noto.otf" \
    "https://github.com/notofonts/noto-cjk/raw/$COMMIT/Sans/SubsetOTF/TC/NotoSansTC-Medium.otf"
echo "$SHA256  $TMP/noto.otf" | shasum -a 256 -c - >/dev/null || {
    echo "NotoSansTC-Medium.otf: SHA-256 is not $SHA256; not writing $OUT" >&2
    exit 1
}
HANZI=$(python3 -c '
cps = set()
for hi in range(0xA4, 0xC7):   # level 1 ends at 0xC67E
    for lo in [*range(0x40, 0x7F), *(range(0xA1, 0xFF) if hi < 0xC6 else ())]:
        try:
            cps.add(ord(bytes([hi, lo]).decode("big5")))
        except UnicodeDecodeError:
            pass
assert len(cps) == 5401, len(cps)
print(",".join(hex(c) for c in sorted(cps)))')
(cd "$TMP" && npx -y lv_font_conv@1.5.3 --font noto.otf --size "$PX" --bpp "$BPP" \
    --format lvgl --lv-font-name "muse_font_zhtw_reply_$PX" --no-compress \
    -r 0x20-0x7E -r 0x3000-0x312F -r 0xFF00-0xFFEF -r "$HANZI" -o font.c)
{ cat <<NOTICE
/*
 * Muse Traditional Chinese reply letters (tools/muse/gen_zhtw_reply_font.sh):
 * Noto Sans TC Medium 2.004 from Noto Sans CJK
 * (https://github.com/notofonts/noto-cjk) at $PX px, $BPP bpp, an unaltered
 * subset.
 * © 2014-2021 Adobe (http://www.adobe.com/).
 * Licensed under the SIL Open Font License 1.1; see LICENSE-noto-cjk.txt.
 * Don't edit: regenerate.
 */

NOTICE
  sed -e 's|#include "lvgl/lvgl.h"|#include "lvgl.h"|' "$TMP/font.c"; } > "$OUT"
echo "wrote $OUT"
