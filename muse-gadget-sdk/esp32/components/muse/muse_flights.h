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

/* 附近的飛機，給小程式讀的裝置「flights」（muse_flights.c）。 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 登記裝置並啟動抓資料的工作；有小程式在讀才會連線。 */
void muse_flights_init(void);

/* USB 序列埠指令：>flights.at=緯度,經度,公里 與 >flights。是這兩個就回 true。 */
bool muse_flights_console(const char *line);

#ifdef __cplusplus
}
#endif
