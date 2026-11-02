/**
 * @file
 * @brief ESP LCD touch: CST816S (I2C)
 */

#pragma once
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_system.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_lcd_touch.h"

/**
 * @brief Create a new CST816S touch driver
 *
 * @note  The I2C bus must be initialized before use this function.
 *
 * @param i2c_bus I2C master bus handle
 * @param config Touch panel configuration
 * @param tp Touch panel handle
 * @return
 *      - ESP_OK: on success
 */
esp_err_t esp_lcd_touch_new_i2c_cst816(i2c_master_bus_handle_t i2c_bus, const esp_lcd_touch_config_t *config, esp_lcd_touch_handle_t *tp);

/**
 * @brief I2C address of the CST816S controller
 *
 */
#define ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS    (0x15)

// I2C settings
#if CONFIG_OBD_HW_VERSION_V2_NEW || CONFIG_OBD_HW_VERSION_V3_NEW
#define I2C_Touch_SDA_IO            7               /*!< GPIO number used for I2C master data  (new boards) */
#define I2C_Touch_SCL_IO            8               /*!< GPIO number used for I2C master clock (new boards) */
#define I2C_Touch_INT_IO            41              /*!< GPIO number used for I2C master data  */
#define I2C_Touch_RST_IO            40              /*!< GPIO number used for I2C master clock */
#define I2C_Touch_PORT              1               /*!< dedicated I2C controller for the touch panel */
#else
/* Waveshare ESP32-S3-Touch-LCD-1.85 (Rev2.0).
 *
 * IMPORTANT: the CST816 sits on its OWN I2C bus (GPIO1 = SDA, GPIO3 = SCL), NOT on the
 * GPIO10/11 "system" bus that carries the TCA9554 IO expander / QMI8658 / PCF85063.
 * Probe the pins empirically if in doubt: only 0x15 responds on this bus, while 0x20
 * (TCA9554) responds on the GPIO10/11 bus. The pin numbers below match the official
 * Waveshare ESP-IDF demo (Touch_Driver/CST816.h) and the xiaozhi-esp32 board config.
 * Touch reset is wired to the TCA9554 IO expander (EXIO1); INT is GPIO4. */
#define I2C_Touch_SDA_IO            1               /*!< GPIO number used for I2C master data  */
#define I2C_Touch_SCL_IO            3               /*!< GPIO number used for I2C master clock */
#define I2C_Touch_INT_IO            4               /*!< GPIO number used for the touch interrupt */
#define I2C_Touch_RST_IO            -1              /*!< not a GPIO: reset goes through EXIO1 */
#define I2C_Touch_PORT              1               /*!< dedicated I2C controller for the touch panel */
#endif
#define I2C_Touch_MASTER_FREQ_HZ    400000          /*!< I2C master clock frequency */

extern esp_lcd_touch_handle_t tp;

void Touch_Init(void);
