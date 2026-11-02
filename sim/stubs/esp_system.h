#pragma once
// ============================================================================
//  esp_system.h / esp_timer.h / esp_random.h / esp_idf_version.h 的 PC 替身
//  （合并成一个文件以免 sim/stubs 里堆满几行的小文件）
// ============================================================================
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- esp_system.h ----------------------------------------------------------
// 真机上会重启芯片；模拟器里只关掉窗口（由 main.c 提供实现）
void esp_restart(void);

// ---- esp_timer.h -----------------------------------------------------------
// 真机返回开机以来的微秒数；模拟器返回进程启动以来的微秒数
int64_t esp_timer_get_time(void);

// ---- esp_random.h ----------------------------------------------------------
uint32_t esp_random(void);

#ifdef __cplusplus
}
#endif
