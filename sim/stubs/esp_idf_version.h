#pragma once
// ============================================================================
//  esp_idf_version.h —— PC 模拟器用的替身
//
//  版本号写成和板上一致的 v5.5.3，只为了让 ui.c 之类的版本判断走真实分支；
//  模拟器不编译那些文件，但保持数值一致可以避免"模拟器和真机行为不同"的困惑。
// ============================================================================
#define ESP_IDF_VERSION_MAJOR 5
#define ESP_IDF_VERSION_MINOR 5
#define ESP_IDF_VERSION_PATCH 3

#define ESP_IDF_VERSION_VAL(major, minor, patch) \
    (((major) << 16) | ((minor) << 8) | (patch))

#define ESP_IDF_VERSION \
    ESP_IDF_VERSION_VAL(ESP_IDF_VERSION_MAJOR, ESP_IDF_VERSION_MINOR, ESP_IDF_VERSION_PATCH)

#define ESP_IDF_VERSION_STRING "5.5.3"
