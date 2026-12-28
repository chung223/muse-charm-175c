/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * CONFIG_MUSE_CHARM_LOOK's colours: the firmware's own, quietened. The screens
 * keep naming the colours they always did; muse_look_rgb() turns each into its
 * low-saturation counterpart, by name for the ones the look picks by hand and
 * by rule (most of the way to its own grey) for the rest, so a colour added
 * upstream is quiet too. Black stays black: the panel is an OLED. Muse's own
 * picture keeps its colours: the avatar renderer (avatar/muse_pixel.c) is a
 * file of its own, built without this one.
 *
 * A file that draws with LVGL includes muse_look_lvgl.h last instead: there
 * lv_color_hex() takes the look's colour. Without the option nothing changes.
 */
#pragma once

#include <stdint.h>
#if defined(__has_include)
#if __has_include("sdkconfig.h")
#include "sdkconfig.h"
#endif
#else
#include "sdkconfig.h"
#endif

#if CONFIG_MUSE_CHARM_LOOK
static inline uint32_t muse_look_rgb(uint32_t rgb)
{
    static const uint32_t PICKED[][2] = {
        /* Text: warm off-white, grey-mauve for the quiet lines. */
        { 0xffffff, 0xf1ede7 }, { 0xf2efff, 0xebe6df }, { 0xf0edf8, 0xebe6df },
        { 0xd8d2ff, 0xe2ddd5 }, { 0x8b84a8, 0x918c96 },
        /* Accents: mist mauve, sage, apricot, brick, mist teal, lake blue. */
        { 0xa77dff, 0xb3a6c6 }, { 0x6ff0bf, 0x9fc0ab }, { 0xffb45c, 0xd6b58a }, { 0xffb54d, 0xd6b58a },
        { 0xff5c5c, 0xcf8a80 }, { 0xff6e6e, 0xcf8a80 }, { 0x3fe0d0, 0x8fc2ba },
        { 0x5cb8ff, 0x8fb3c7 }, { 0xe07bff, 0xc3a3bd }, { 0x7c72d0, 0x8c88a6 }, { 0xa9c0ff, 0xa9b4c9 },
        { 0x80bfff, 0x9bb6c9 }, { 0x64d4ff, 0x8fbccb }, { 0xffd060, 0xd9c08a }, { 0x8b7845, 0x8b8062 },
        /* Surfaces: neutral warm darks in place of the violet ones. */
        { 0x1a1530, 0x1b1a1f }, { 0x2e2552, 0x302e38 }, { 0x140f22, 0x151418 }, { 0x1d1733, 0x1f1e24 },
        { 0x3a3358, 0x3b3942 }, { 0x201a35, 0x212026 }, { 0x3a3052, 0x3a3840 }, { 0x2a2345, 0x2b2a31 },
        { 0x171321, 0x18171b }, { 0x211a32, 0x222127 },
    };
    rgb &= 0xffffff;
    for (unsigned i = 0; i < sizeof(PICKED) / sizeof(PICKED[0]); i++) {
        if (PICKED[i][0] == rgb) {
            return PICKED[i][1];
        }
    }
    int r = (int)(rgb >> 16), g = (int)((rgb >> 8) & 255), b = (int)(rgb & 255);
    int hi = r > g ? r : g, lo = r < g ? r : g;
    hi = hi > b ? hi : b;
    lo = lo < b ? lo : b;
    if (hi - lo < 16) {
        return rgb;   /* a grey already, black and the page dots among them */
    }
    int y = (r * 54 + g * 183 + b * 19) >> 8;   /* its own grey */
    r = (r * 2 + y * 3) / 5;
    g = (g * 2 + y * 3) / 5;
    b = (b * 2 + y * 3) / 5;
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}
#else
static inline uint32_t muse_look_rgb(uint32_t rgb)
{
    return rgb;
}
#endif
