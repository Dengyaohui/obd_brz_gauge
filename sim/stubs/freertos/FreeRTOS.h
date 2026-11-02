#pragma once
// ============================================================================
//  freertos/FreeRTOS.h —— PC 模拟器用的最小替身
//
//  只有 ui_ScreenPageBLEScan.c（互斥锁）和 ui_ScreenPageOTAMode.c（vTaskDelay）
//  用到 FreeRTOS，而且都是"保护 LVGL 访问 / 等一小会儿"这种在单线程模拟器里
//  没有实际意义的东西，所以这里只做类型和宏的占位。
// ============================================================================
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t TickType_t;
typedef int      BaseType_t;

#define pdTRUE      1
#define pdFALSE     0
#define pdPASS      pdTRUE
#define pdFAIL      pdFALSE

#define portMAX_DELAY   0xFFFFFFFFu
#define configTICK_RATE_HZ 1000

// 默认按 1 kHz 节拍换算（和板上的 sdkconfig 一致）
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define pdTICKS_TO_MS(t)  ((uint32_t)(t))

#ifdef __cplusplus
}
#endif
