#pragma once
// ============================================================================
//  esp_err.h —— PC 模拟器用的最小替身
//
//  目的：让 main/ 下的真实代码（nvs_storage.h 等）能原样编译，不必复制粘贴
//  任何项目结构体。真实工程里这个头文件由 ESP-IDF 提供，PC 上不存在，所以
//  用 sim/stubs 目录"遮蔽"它（include 顺序里 sim/stubs 排在 ESP-IDF 之前）。
//
//  只实现被 UI 代码真正用到的部分，不要指望它和 ESP-IDF 行为一致。
// ============================================================================
#include <stdint.h>

typedef int esp_err_t;

#define ESP_OK                  0
#define ESP_FAIL                -1

#define ESP_ERR_NO_MEM          0x101
#define ESP_ERR_INVALID_ARG     0x102
#define ESP_ERR_INVALID_STATE   0x103
#define ESP_ERR_INVALID_SIZE    0x104
#define ESP_ERR_NOT_FOUND       0x105
#define ESP_ERR_NOT_SUPPORTED   0x106
#define ESP_ERR_TIMEOUT         0x107

// 真机上这些宏会打印错误并 abort/重启；模拟器里只保留"执行表达式"，
// 否则一个配置缺失就会直接把预览进程杀掉，反而更难排查。
#define ESP_ERROR_CHECK(x)                     do { (void)(x); } while (0)
#define ESP_ERROR_CHECK_WITHOUT_ABORT(x)       do { (void)(x); } while (0)

#ifdef __cplusplus
extern "C" {
#endif

const char *esp_err_to_name(esp_err_t code);

#ifdef __cplusplus
}
#endif
