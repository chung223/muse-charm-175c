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
#include "muse_dual_boot.h"

#include <string.h>

#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "muse_input.h"

static const char *TAG = "muse_dual_boot";

static volatile muse_dual_boot_state_t s_state;

/* The other slot, if what it holds is an app and not a copy of this one. */
static const esp_partition_t *other_app(void)
{
    const esp_partition_t *slot = esp_ota_get_next_update_partition(NULL);
    esp_app_desc_t there;
    if (!slot || esp_ota_get_partition_description(slot, &there) != ESP_OK) {
        return NULL;
    }
    const esp_app_desc_t *here = esp_app_get_description();
    if (!strncmp(there.project_name, here->project_name, sizeof(there.project_name))) {
        return NULL;   /* Muse's own, left by an update before this build */
    }
    ESP_LOGI(TAG, "%s: %.32s %.32s", slot->label, there.project_name, there.version);
    return slot;
}

/* A task with an internal stack: esp_ota_set_boot_partition() maps the image
 * to verify it, which a stack in PSRAM doesn't survive (muse_stack.h). */
static void switch_task(void *arg)
{
    (void)arg;
    const esp_partition_t *slot = other_app();
    if (!slot) {
        s_state = MUSE_DUAL_BOOT_NONE;
    } else {
        /* Verifies the whole image (and its signature, with
         * CONFIG_SECURE_SIGNED_ON_UPDATE: the other app is signed with this
         * build's key), then writes the boot choice, marked new: the
         * bootloader starts it once (muse_dual_boot.h). */
        esp_err_t err = esp_ota_set_boot_partition(slot);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "%s not started: %s", slot->label, esp_err_to_name(err));
            s_state = MUSE_DUAL_BOOT_FAILED;
        } else {
            muse_input_request_restart();   /* ends a call first, as Restart does */
        }
    }
    vTaskDelete(NULL);
}

void muse_dual_boot_switch(void)
{
    if (s_state == MUSE_DUAL_BOOT_WORKING) {
        return;
    }
    s_state = MUSE_DUAL_BOOT_WORKING;
    /* 8 KB: the image's RSA signature check, as mg_ble.c's WORKER_STACK. */
    if (xTaskCreate(switch_task, "dual_boot", 8192, NULL, tskIDLE_PRIORITY + 2, NULL) != pdPASS) {
        s_state = MUSE_DUAL_BOOT_FAILED;
    }
}

muse_dual_boot_state_t muse_dual_boot_state(void)
{
    return s_state;
}

void muse_dual_boot_clear(void)
{
    if (s_state != MUSE_DUAL_BOOT_WORKING) {
        s_state = MUSE_DUAL_BOOT_IDLE;
    }
}
