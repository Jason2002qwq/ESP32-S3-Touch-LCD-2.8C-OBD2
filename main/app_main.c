/*
 * A live OBD2 dashboard for motorcycles on the Waveshare
 * ESP32-S3-Touch-LCD-2.8C (480x480 ST7701 RGB + GT911 + PCA9554),
 * reading the bike through a BLE ELM327 adapter.
 * See README.md for the pages and docs/ for how it works.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "app.h"
#include "board_power.h"
#include "log_export.h"
#include "mem_report.h"
#include "obd_task.h"
#include "sd_log.h"
#include "sensor_task.h"
#include "sensors/wallclock.h"
#include "ui/ui.h"

static const char *TAG = "dash";

void app_main(void)
{
    // 2.8C 上若无 1.85B 同款电源管理/断电唤醒电路，需确认 board_power_wake_check() 不会阻塞或误判关机
    board_power_wake_check();

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }

    mem_checkpoint("boot");
    app_shared_init();

    // 已移除 1.85B 专属日志标签过滤；若 2.8C BSP 日志过多，可替换为 2.8C 对应 TAG
    // esp_log_level_set("esp32_s3_touch_lcd_2_8C", ESP_LOG_WARN);

    // Display first, backlight off: the splash fades it in.
    // 2.8C 为 480x480 圆形 RGB 屏，实际装车方向和触摸轴向可能需微调 rotation / touch_flags
    bsp_display_cfg_t cfg = {
        .lv_adapter_cfg = ESP_LV_ADAPTER_DEFAULT_CONFIG(),
        .rotation = ESP_LV_ADAPTER_ROTATE_0,
        .tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_NONE,
        .touch_flags = {.swap_xy = 0, .mirror_x = 0, .mirror_y = 0},
    };
    cfg.lv_adapter_cfg.task_stack_size = 10 * 1024;   // 6.4 KB used at most (Rides sheet); drawing runs in swdraw
    bsp_display_start_with_config(&cfg);

    // 2.8C 背光控制位于 GPIO6，需确保底层 BSP 的 bsp_display_brightness_set() 已映射到 GPIO6
    bsp_display_brightness_set(0);
    mem_checkpoint("display");

    ui_start();
    mem_checkpoint("splash");
    wallclock_init();   // before the card: rides get a date

    // 以下外设启动项需核对是否依赖 1.85B 特有硬件（如 IMU / 电量计 / SD 引脚）
    sd_log_start();
    mem_checkpoint("sd log");
    log_export_start();
    mem_checkpoint("log export");
    sensor_task_start();
    mem_checkpoint("sensors");
    obd_task_start();
    mem_checkpoint("obd");

    ESP_LOGI(TAG, "started (%s)", app_settings()->demo ? "demo" : "looking for the adapter");

    // Every minute for the first 5 minutes, then every 10.
    for (int i = 0;; i++) {
        vTaskDelay(pdMS_TO_TICKS((i < 5 ? 60 : 600) * 1000));
        mem_report_tasks();
    }
}