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
 * The Charm look's colours (muse_look.h) for a file that draws with LVGL:
 * included last, it makes that file's lv_color_hex() take the look's colour
 * for the one it names. Without CONFIG_MUSE_CHARM_LOOK nothing changes.
 */
#pragma once

#include "lvgl.h"
#include "muse_look.h"

#if CONFIG_MUSE_CHARM_LOOK
#define lv_color_hex(c) lv_color_hex(muse_look_rgb(c))
#endif
