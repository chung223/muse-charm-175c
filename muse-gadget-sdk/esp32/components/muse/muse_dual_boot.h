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
#pragma once

#include <stdbool.h>

/*
 * A second app in the other app slot (CONFIG_MUSE_DUAL_BOOT): firmware that
 * is not Muse's, flashed there by hand (a voice app that talks to another
 * service, on this board), which Settings starts with "Switch to ...".
 *
 * The switch makes that slot the next boot's and restarts. Muse's bootloader
 * rolls back (CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE): the slot is started
 * once, and the reset after it, whatever its cause, is Muse again, unless the
 * other app has marked itself valid. So an app that hangs costs one press of
 * RESET, and the way back needs nothing of the other app.
 *
 * The build has no firmware updates (CONFIG_HOMEHUB_OTA_ENABLED is off, as
 * the option's Kconfig asks): an update is written to that slot.
 */
typedef enum {
    MUSE_DUAL_BOOT_IDLE,       /* nothing asked */
    MUSE_DUAL_BOOT_WORKING,    /* checking the image, then the restart */
    MUSE_DUAL_BOOT_NONE,       /* the slot has no app that isn't this one */
    MUSE_DUAL_BOOT_FAILED,     /* the image didn't verify, or the boot choice wasn't written */
} muse_dual_boot_state_t;

/* Checks the other slot's image and, if it holds, restarts into it as
 * Settings' Restart row does (muse_input_request_restart()). Returns at
 * once: the work is a task's of its own, off LVGL's stack. */
void muse_dual_boot_switch(void);

/* Where that stands, for the row's text. NONE and FAILED stay until the next
 * muse_dual_boot_switch() or muse_dual_boot_clear(). */
muse_dual_boot_state_t muse_dual_boot_state(void);
void muse_dual_boot_clear(void);
