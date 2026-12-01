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
#elif CONFIG_OBD_TOUCH_SHARED_I2C_BUS
/* ESP32-S3-Touch-LCD-1.85C.
 *
 * Same LCD pinout as the 1.85/Rev2.0, but the CST816 is NOT on its own bus: it
 * hangs on the GPIO10/11 system bus together with the TCA9554 expander
 * (SCL=GPIO10, SDA=GPIO11, 400 kHz), with INT=GPIO4 and reset still routed
 * through TCA9554 EXIO1. Matches the official Waveshare 1.85C demo
 * (Touch_Driver/CST816.h: I2C_Touch_SDA_IO 11, I2C_Touch_SCL_IO 10,
 * I2C_Touch_MASTER_NUM 0). Because the bus already exists, Touch_Init() reuses
 * I2C_GetBusHandle() instead of creating a second master on these pins. */
#define I2C_Touch_SDA_IO            11              /*!< GPIO number used for I2C master data  */
#define I2C_Touch_SCL_IO            10              /*!< GPIO number used for I2C master clock */
#define I2C_Touch_INT_IO            4               /*!< GPIO number used for the touch interrupt */
#define I2C_Touch_RST_IO            -1              /*!< not a GPIO: reset goes through EXIO1 */
#define I2C_Touch_PORT              0               /*!< shared system I2C controller */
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

/* ---------------------------------------------------------------------------
 *  AUTO-DETECT: 1.85 (Rev2.0) vs 1.85C — one firmware for both
 *
 *  The two boards share EVERYTHING except the touch bus:
 *    - identical LCD pins and identical ST77916 init sequence
 *    - identical touch INT (GPIO4) and reset wiring (TCA9554 EXIO1)
 *    - different I2C bus for the CST816:
 *        1.85  : dedicated bus  GPIO1 (SDA) / GPIO3 (SCL), i2c port 1
 *        1.85C : system bus     GPIO11(SDA) / GPIO10(SCL), i2c port 0, shared with TCA9554
 *  Touch_Init() probes address 0x15 on the system bus first. Only the 1.85C answers
 *  there (on a 1.85 that bus carries TCA9554 0x20 / QMI8658 / PCF85063 and nothing
 *  is at 0x15), so no build-time choice is needed any more.
 *
 *  CONFIG_OBD_TOUCH_SHARED_I2C_BUS=y still forces the 1.85C wiring, as a debug escape
 *  hatch if auto-detection ever misbehaves on a particular batch.
 *
 *  NOTE: the V2/V3 "new board" profiles above are NOT auto-detectable (different LCD
 *  init sequence), so they keep their compile-time selection.
 * ------------------------------------------------------------------------- */
#define I2C_Touch_AUTODETECT        1
#define I2C_Touch_Shared_SDA_IO     11              /*!< 1.85C: CST816 on the system bus */
#define I2C_Touch_Shared_SCL_IO     10              /*!< 1.85C: CST816 on the system bus */
#endif
#define I2C_Touch_MASTER_FREQ_HZ    400000          /*!< I2C master clock frequency */

extern esp_lcd_touch_handle_t tp;

void Touch_Init(void);
