// 電腦版替身：只提供 View.cpp 用到的名稱，螢幕換成記憶體裡的一張圖。
#pragma once
#include "esp_err.h"
#include "lvgl.h"
#define BSP_LCD_H_RES 466
#define BSP_LCD_V_RES 466
typedef enum { ESP_LV_ADAPTER_ROTATE_0 } esp_lv_adapter_rotation_t;
typedef enum { ESP_LV_ADAPTER_TEAR_AVOID_MODE_NONE } esp_lv_adapter_tear_avoid_mode_t;
typedef enum { ESP_LV_ADAPTER_PANEL_IF_OTHER } esp_lv_adapter_panel_if_t;
struct esp_lv_adapter_config_t { int task_priority; int task_core_id; };
#define ESP_LV_ADAPTER_DEFAULT_CONFIG() esp_lv_adapter_config_t{}
struct bsp_display_cfg_t {
  esp_lv_adapter_config_t lv_adapter_cfg;
  esp_lv_adapter_rotation_t rotation;
  esp_lv_adapter_tear_avoid_mode_t tear_avoid_mode;
  struct { unsigned mirror_x : 1, mirror_y : 1; } touch_flags;
};
struct bsp_display_config_t { int max_transfer_sz; };
typedef void *esp_lcd_panel_handle_t;
typedef void *esp_lcd_panel_io_handle_t;
typedef void *esp_lcd_touch_handle_t;
struct esp_lv_adapter_display_config_t {
  esp_lcd_panel_handle_t panel; esp_lcd_panel_io_handle_t panel_io;
  struct { esp_lv_adapter_panel_if_t interface; esp_lv_adapter_rotation_t rotation; int hor_res, ver_res, buffer_height; bool use_psram, require_double_buffer; } profile;
  esp_lv_adapter_tear_avoid_mode_t tear_avoid_mode;
};
struct esp_lv_adapter_touch_config_t { lv_display_t *display; esp_lcd_touch_handle_t touch; };
#define ESP_LV_ADAPTER_TOUCH_DEFAULT_CONFIG(d, t) esp_lv_adapter_touch_config_t{(d), (t)}
esp_err_t esp_lv_adapter_init(const esp_lv_adapter_config_t *);
esp_err_t bsp_display_new(const bsp_display_config_t *, esp_lcd_panel_handle_t *, esp_lcd_panel_io_handle_t *);
lv_display_t *esp_lv_adapter_register_display(const esp_lv_adapter_display_config_t *);
esp_err_t bsp_touch_new(const bsp_display_cfg_t *, esp_lcd_touch_handle_t *);
void *esp_lv_adapter_register_touch(const esp_lv_adapter_touch_config_t *);
esp_err_t esp_lv_adapter_start();
esp_err_t bsp_display_brightness_set(int);
esp_err_t bsp_display_lock(uint32_t);
void bsp_display_unlock();
