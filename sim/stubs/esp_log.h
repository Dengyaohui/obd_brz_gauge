#pragma once
// ============================================================================
//  esp_log.h —— PC 模拟器用的最小替身
//
//  把 ESP_LOGx 映射到控制台输出。日志级别用环境变量 SIM_LOG_LEVEL 控制
//  （0=关 / 1=error / 2=warn / 3=info / 4=debug），默认 2。
//
//  为什么不用空宏：界面初始化时如果读配置失败、找不到页面，日志是唯一的线索。
// ============================================================================
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

void sim_log_emit(char level, const char *tag, const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#define ESP_LOGE(tag, fmt, ...) sim_log_emit('E', tag, fmt, ##__VA_ARGS__)
#define ESP_LOGW(tag, fmt, ...) sim_log_emit('W', tag, fmt, ##__VA_ARGS__)
#define ESP_LOGI(tag, fmt, ...) sim_log_emit('I', tag, fmt, ##__VA_ARGS__)
#define ESP_LOGD(tag, fmt, ...) sim_log_emit('D', tag, fmt, ##__VA_ARGS__)
#define ESP_LOGV(tag, fmt, ...) sim_log_emit('V', tag, fmt, ##__VA_ARGS__)

// 少数代码会用到带级别的通用宏，一并提供，避免逐个改工程代码
#define ESP_LOG_LEVEL(level, tag, fmt, ...) \
    sim_log_emit('I', tag, fmt, ##__VA_ARGS__)
#define ESP_LOG_LEVEL_LOCAL(level, tag, fmt, ...) \
    sim_log_emit('I', tag, fmt, ##__VA_ARGS__)

#define ESP_EARLY_LOGE(tag, fmt, ...) sim_log_emit('E', tag, fmt, ##__VA_ARGS__)
#define ESP_EARLY_LOGW(tag, fmt, ...) sim_log_emit('W', tag, fmt, ##__VA_ARGS__)
#define ESP_EARLY_LOGI(tag, fmt, ...) sim_log_emit('I', tag, fmt, ##__VA_ARGS__)

#define ESP_LOG_BUFFER_HEX(tag, buf, len) do { (void)(tag); (void)(buf); (void)(len); } while (0)
#define ESP_LOG_BUFFER_HEXDUMP(tag, buf, len, level) \
    do { (void)(tag); (void)(buf); (void)(len); (void)(level); } while (0)
