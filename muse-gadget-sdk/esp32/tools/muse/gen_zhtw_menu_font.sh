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

# Regenerates components/muse/fonts/muse_font_zhtw_20.c: Noto Sans TC Medium
# at 20 px, 4 bpp, for the letters above ASCII that muse_lang.c's Traditional
# Chinese tables (CONFIG_MUSE_UI_LANG_ZH_TW) use, so the menu and the settings
# pages draw their hanzi at the size of the Montserrat 20 beside them. The
# other sizes take the caption font's 16 px (muse_font_cjk_noto_tc_16.c): a
# set for each would not fit a 4 MB app slot with calls and apps. Run it again
# after changing those tables. Needs curl, shasum, python3 and npx.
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

LETTERS=$(python3 - "$HERE/components/muse/muse_lang.c" <<'EOF'
import re
import sys

source = open(sys.argv[1], encoding="utf-8").read()
start = source.index("#elif CONFIG_MUSE_UI_LANG_ZH_TW\n")
tables = source[start:source.index("#endif /* language tables */", start)]
letters = set()
for text in re.findall(r'"((?:[^"\\]|\\.)*)"', tables):
    letters.update(ord(c) for c in text if ord(c) > 0x7E)
assert letters, "no Traditional Chinese tables in muse_lang.c"
print(",".join(hex(c) for c in sorted(letters)))
EOF
)

for PX in 20; do
    OUT="$HERE/components/muse/fonts/muse_font_zhtw_$PX.c"
    (cd "$TMP" && npx -y lv_font_conv@1.5.3 --font noto.otf --size "$PX" --bpp 4 \
        --format lvgl --lv-font-name "muse_font_zhtw_$PX" --no-compress -r "$LETTERS" -o font.c)
    { cat <<EOF
/*
 * Muse Traditional Chinese letters (tools/muse/gen_zhtw_menu_font.sh): Noto
 * Sans TC Medium 2.004 from Noto Sans CJK
 * (https://github.com/notofonts/noto-cjk) at $PX px, an unaltered subset.
 * © 2014-2021 Adobe (http://www.adobe.com/).
 * Licensed under the SIL Open Font License 1.1; see LICENSE-noto-cjk.txt.
 * Don't edit: regenerate.
 */

EOF
      sed -e 's|#include "lvgl/lvgl.h"|#include "lvgl.h"|' "$TMP/font.c"; } > "$OUT"
    echo "wrote $OUT"
done
