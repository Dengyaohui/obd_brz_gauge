#pragma once
// 见 freertos/FreeRTOS.h
//
// 模拟器是单线程的（LVGL 只在主循环里跑），所以"锁"退化成永远成功。
// 这样界面代码原样就能编译，不需要为了预览去改工程源码。
#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void *SemaphoreHandle_t;

SemaphoreHandle_t xSemaphoreCreateMutex(void);
BaseType_t        xSemaphoreTake(SemaphoreHandle_t sem, TickType_t timeout);
BaseType_t        xSemaphoreGive(SemaphoreHandle_t sem);

#ifdef __cplusplus
}
#endif
