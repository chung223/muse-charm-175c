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

# Regenerates the fonts of CONFIG_MUSE_ZHTW_MORE_HANZI: Big5's level 2, the
# 7652 less frequently used hanzi (喵, 啥, 欸, 菇, 粿 are among them), which
# the Noto Sans TC caption font (gen_cjk_noto_tc_font.sh: level 1) and the
# Charm look's reply font (gen_zhtw_reply_font.sh) lack and draw as a box.
#   components/muse/fonts/muse_font_zhtw_more_16.c        16 px, 2 bpp, behind the caption font
#   components/muse/fonts/muse_font_zhtw_reply_more_32.c  32 px, 1 bpp, behind the reply font
# Fewer grey levels than the fonts they stand behind: these letters are rare,
# and at 4 and 2 bpp the pair is 2 MB, not 1.2. Needs curl, shasum, python3
# and npx.
set -eu

HERE="$(cd "$(dirname "$0")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# Noto Sans TC Medium 2.004, the file gen_cjk_noto_tc_font.sh takes, from the
# same noto-cjk commit; anything else that comes back stops the script.
COMMIT=f8d157532fbfaeda587e826d4cd5b21a49186f7c
SHA256=bf206dca0975779bac71cb49a037a364156ca98a0c431b1b7d6b29fb8952ac7e
curl -fsSL -o "$TMP/noto.otf" \
    "https://github.com/notofonts/noto-cjk/raw/$COMMIT/Sans/SubsetOTF/TC/NotoSansTC-Medium.otf"
echo "$SHA256  $TMP/noto.otf" | shasum -a 256 -c - >/dev/null || {
    echo "NotoSansTC-Medium.otf: SHA-256 is not $SHA256; not writing the fonts" >&2
    exit 1
}
HANZI=$(python3 -c '
cps = set()
for hi in range(0xC9, 0xFA):   # level 2: 0xC940 to 0xF9D5
    for lo in [*range(0x40, 0x7F), *range(0xA1, 0xFF)]:
        if (hi << 8 | lo) > 0xF9D5:
            continue
        try:
            cps.add(ord(bytes([hi, lo]).decode("big5")))
        except UnicodeDecodeError:
            pass
assert len(cps) == 7652, len(cps)
print(",".join(hex(c) for c in sorted(cps)))')

# name, px, bpp
for FONT in "muse_font_zhtw_more_16 16 2" "muse_font_zhtw_reply_more_32 32 1"; do
    set -- $FONT
    NAME=$1 PX=$2 BPP=$3
    OUT="$HERE/components/muse/fonts/$NAME.c"
    (cd "$TMP" && npx -y lv_font_conv@1.5.3 --font noto.otf --size "$PX" --bpp "$BPP" \
        --format lvgl --lv-font-name "$NAME" --no-compress -r "$HANZI" -o font.c)
    { cat <<NOTICE
/*
 * Muse Traditional Chinese, Big5's level 2 hanzi
 * (tools/muse/gen_zhtw_more_fonts.sh): Noto Sans TC Medium 2.004 from Noto
 * Sans CJK (https://github.com/notofonts/noto-cjk) at $PX px, $BPP bpp, an
 * unaltered subset.
 * © 2014-2021 Adobe (http://www.adobe.com/).
 * Licensed under the SIL Open Font License 1.1; see LICENSE-noto-cjk.txt.
 * Don't edit: regenerate.
 */

NOTICE
      sed -e 's|#include "lvgl/lvgl.h"|#include "lvgl.h"|' "$TMP/font.c"; } > "$OUT"
    echo "wrote $OUT"
done
