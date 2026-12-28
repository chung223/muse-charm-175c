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

"""The screen's translations (components/muse/muse_lang.c): each is looked up
by English text that's still in the code, keeps its format conversions, and
draws with letters its fonts have."""

from __future__ import annotations

import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MUSE = ROOT / "components" / "muse"
ENTRY = re.compile(r'\{ "((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)" \}')
CONVERSION = re.compile(r"%[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|j|z|t|L)?[diouxXcsfeEgGpn%]")
# The VN board's caption band: one line of Unifont's 8 px wide letters across
# its 284 px, which a caption of the firmware's own must fit to be read whole
# where it doesn't roll by (muse_ui.c).
VN_BAND_COLUMNS = 284 // 8
GADGET_NAME = "MuseGadget-A1B2C3"


# Each language's tables, and the Montserrat letter fonts its menu falls back on.
LANGUAGES = {
    "vi": ("#if CONFIG_MUSE_UI_LANG_VI\n", "#elif CONFIG_MUSE_UI_LANG_PT_BR\n", "muse_font_vi", (12, 14, 20, 28)),
    "pt_br": ("#elif CONFIG_MUSE_UI_LANG_PT_BR\n", "#elif CONFIG_MUSE_UI_LANG_ZH_TW\n", "muse_font_pt", (12, 14, 16, 20, 28)),
    "zh_tw": ("#elif CONFIG_MUSE_UI_LANG_ZH_TW\n", "#endif /* language tables */", "muse_font_zhtw", (20,)),
}


def tables(lang: str = "vi") -> dict[str, list[tuple[str, str]]]:
    source = (MUSE / "muse_lang.c").read_text(encoding="utf-8")
    start, end, _, _ = LANGUAGES[lang]
    source = source[source.index(start):source.index(end)]
    found = {}
    for name, body in re.findall(r"static const muse_lang_entry_t (\w+)\[\] = \{(.*?)\n\};", source, re.S):
        found[name] = [(en.replace('\\"', '"'), text.replace('\\"', '"')) for en, text in ENTRY.findall(body)]
    return found


class LangTest(unittest.TestCase):
    lang = "vi"

    def setUp(self) -> None:
        self.tables = tables(self.lang)

    def test_tables_have_entries(self) -> None:
        for name, entries in self.tables.items():
            english = [en for en, _ in entries]
            self.assertEqual(len(english), len(set(english)), f"{name} repeats an entry")

    def test_english_is_still_in_the_code(self) -> None:
        code = "".join(
            p.read_text(encoding="utf-8")
            for p in sorted(MUSE.glob("*.c*"))
            if p.name != "muse_lang.c"
        )
        # A sentence written as adjacent literals is one string too.
        code += re.sub(r'"[ \t]*\\?\n[ \t]*"', "", code)
        literals = {s.replace('\\"', '"') for s in re.findall(r'"((?:[^"\\\n]|\\.)*)"', code)}
        for name, entries in self.tables.items():
            for en, _ in entries:
                self.assertTrue(en in literals, f"{name}: nothing in the code says {en!r} any more")

    def test_translations_keep_their_conversions(self) -> None:
        for name, entries in self.tables.items():
            for en, text in entries:
                self.assertEqual(CONVERSION.findall(text), CONVERSION.findall(en), f"{name}: {en!r}")

    def test_captions_fit_the_vn_band(self) -> None:
        values = {"%s": GADGET_NAME, "%d": "100", "%.1f": "12.3", "%%": "%"}
        for en, text in self.tables["MESSAGES"]:
            shown = CONVERSION.sub(lambda m: values[m.group(0)], text)
            self.assertLessEqual(len(shown), VN_BAND_COLUMNS, f"{en!r}: {shown!r}")

    def test_every_letter_is_in_the_fonts(self) -> None:
        def glyphs(name: str) -> set[int]:
            font = (MUSE / "fonts" / name).read_text(encoding="utf-8")
            return {int(cp, 16) for cp in re.findall(r"/\* U\+([0-9A-F]+) ", font)}

        latin = glyphs("muse_font_latin_16.c")
        for name, entries in self.tables.items():
            for en, text in entries:
                missing = sorted({c for c in text if ord(c) not in latin})
                self.assertEqual(missing, [], f"{name}: {text!r}")
        # The menu is in Montserrat too: ASCII built in, the rest from the
        # language's letters at each size.
        _, _, font, sizes = LANGUAGES[self.lang]
        for px in sizes:
            has = glyphs(f"{font}_{px}.c")
            for en, text in self.tables["MENU"]:
                missing = sorted({c for c in text if ord(c) > 0x7E and ord(c) not in has})
                self.assertEqual(missing, [], f"{px} px: {text!r}")


class PortugueseLangTest(LangTest):
    lang = "pt_br"

    def test_status_names_have_no_accents(self) -> None:
        # The state label is unscii 8, which has ASCII only.
        for en, text in self.tables["STATUS"]:
            self.assertTrue(text.isascii(), en)


class TraditionalChineseLangTest(LangTest):
    lang = "zh_tw"

    def test_translations_keep_their_conversions(self) -> None:
        # "1% steps" reads as a conversion with the space flag; a sentence
        # that isn't a format has none to keep.
        def conversions(text: str) -> list[str]:
            return [c for c in CONVERSION.findall(text) if " " not in c]

        for name, entries in self.tables.items():
            for en, text in entries:
                self.assertEqual(conversions(text), conversions(en), f"{name}: {en!r}")

    def test_captions_fit_the_vn_band(self) -> None:
        self.skipTest("the VN board's band is Unifont; this language is Noto Sans TC's")

    def test_every_letter_is_in_the_fonts(self) -> None:
        def glyphs(name: str) -> set[int]:
            font = (MUSE / "fonts" / name).read_text(encoding="utf-8")
            return {int(cp, 16) for cp in re.findall(r"/\* U\+([0-9A-F]+) ", font)}

        # Every table's hanzi are in the caption font, which draws the state,
        # the captions, and the menu beside every Montserrat but 20 px.
        caption = glyphs("muse_font_cjk_noto_tc_16.c")
        menu_20 = glyphs("muse_font_zhtw_20.c")
        for name, entries in self.tables.items():
            for en, text in entries:
                letters = {c for c in text if ord(c) > 0x7E}
                self.assertEqual(sorted(c for c in letters if ord(c) not in caption), [], f"{name}: {text!r}")
                # At 20 px a label is whole in one size only if the set has
                # all its hanzi (muse_lang_label_font()).
                self.assertEqual(sorted(c for c in letters if ord(c) not in menu_20), [], f"20 px, {name}: {text!r}")

    def test_the_20_px_set_is_the_tables_letters(self) -> None:
        font = (MUSE / "fonts" / "muse_font_zhtw_20.c").read_text(encoding="utf-8")
        has = {int(cp, 16) for cp in re.findall(r"/\* U\+([0-9A-F]+) ", font)}
        source = (MUSE / "muse_lang.c").read_text(encoding="utf-8")
        start, end, _, _ = LANGUAGES[self.lang]
        source = source[source.index(start):source.index(end)]
        used = {ord(c) for text in re.findall(r'"((?:[^"\\]|\\.)*)"', source) for c in text if ord(c) > 0x7E}
        self.assertEqual(has, used, "run tools/muse/gen_zhtw_menu_font.sh again")


if __name__ == "__main__":
    unittest.main()
