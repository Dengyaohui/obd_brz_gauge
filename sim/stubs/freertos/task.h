#pragma once
// 见 freertos/FreeRTOS.h
#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

// 模拟器里"延时"就是让出 CPU 给窗口消息循环
void vTaskDelay(TickType_t ticks);
TickType_t xTaskGetTickCount(void);

#ifdef __cplusplus
}
#endif
