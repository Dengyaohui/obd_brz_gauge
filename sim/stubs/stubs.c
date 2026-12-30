// ============================================================================
//  sim/stubs/stubs.c —— ESP-IDF / 应用层"假实现"
//
//  这里放的是 **被 UI 代码引用、但模拟器不打算真实运行** 的那部分功能：
//    * NVS 配置存储  → 用一份内存里的默认配置代替
//    * BLE / ELM327  → 永远"未连接"
//    * FreeRTOS 锁   → 单线程下永远成功
//    * ui.c / ui_ext.c 里的少量函数 → 空实现
//
//  这样 main/ 下的界面代码可以**一行都不改**就编译进 PC 程序。
//  判断标准：只要某个符号能被真实实现完美替代（NVS 就是纯数据），就在这打桩；
//  只有 UI 页面本身才编译真实源码。
// ============================================================================
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <windows.h>

#include "app_sim.h"

#include "esp_err.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_idf_version.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "bsp_obd_dsp/nvs_storage.h"
#include "bsp_obd_dsp/elm327_ble_client.h"
#include "bsp_obd_dsp/gauge_pair_ble_client.h"
#include "bsp_obd_dsp/espnow_link.h"
#include "bsp_obd_dsp/rs485_brake_temp.h"
#include "app_obd_dsp/ota_wifi_server.h"

#include "lvgl.h"
#include "ui.h"
#include "ui_ext.h"
#include "ui_i18n.h"   // I18N_FONT(): 中文要用带汉字的字体

// ---------------------------------------------------------------------------
//  日志
// ---------------------------------------------------------------------------
static int sim_log_level(void)
{
    static int level = -1;
    if (level < 0) {
        const char *env = getenv("SIM_LOG_LEVEL");
        level = env ? atoi(env) : 2;    // 默认只显示 error/warn
    }
    return level;
}

void sim_log_emit(char level, const char *tag, const char *fmt, ...)
{
    int need = (level == 'E') ? 1 : (level == 'W') ? 2 : (level == 'I') ? 3 : 4;
    if (sim_log_level() < need) return;

    va_list ap;
    va_start(ap, fmt);
    printf("[%c] %-14s ", level, tag ? tag : "?");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
    fflush(stdout);
}

const char *esp_err_to_name(esp_err_t code)
{
    switch (code) {
        case ESP_OK:   return "ESP_OK";
        case ESP_FAIL: return "ESP_FAIL";
        default:       return "ESP_ERR";
    }
}

// ---------------------------------------------------------------------------
//  strlcat / strlcpy（BSD 语义）
//
//  ESP-IDF 的 newlib 自带这两个函数，Windows UCRT 没有；工程代码在拼滚轮选项时
//  用到 strlcat。声明在 sim_compat.h（由 -include 强制注入），实现放这里。
//
//  语义要点：返回值是"想要写入的总长度"，调用者用它判断有没有被截断。
// ---------------------------------------------------------------------------
size_t strlcpy(char *dst, const char *src, size_t siz)
{
    size_t src_len = strlen(src);
    if (siz > 0) {
        size_t n = (src_len >= siz) ? (siz - 1) : src_len;
        memcpy(dst, src, n);
        dst[n] = '\0';
    }
    return src_len;
}

size_t strlcat(char *dst, const char *src, size_t siz)
{
    size_t dst_len = 0;
    while (dst_len < siz && dst[dst_len] != '\0') {
        dst_len++;
    }
    if (dst_len == siz) {
        return siz + strlen(src);       // dst 没有结尾 0，无法追加
    }
    return dst_len + strlcpy(dst + dst_len, src, siz - dst_len);
}

// ---------------------------------------------------------------------------
//  时间 / 随机
// ---------------------------------------------------------------------------
int64_t esp_timer_get_time(void)
{
    return (int64_t)GetTickCount64() * 1000LL;   // ms -> us
}

uint32_t esp_random(void)
{
    return (uint32_t)rand();
}

// esp_restart() 在 main.c 里实现（请求退出窗口），这里不重复定义

// ---------------------------------------------------------------------------
//  FreeRTOS：单线程模拟器里锁没有意义，全部退化成成功
// ---------------------------------------------------------------------------
SemaphoreHandle_t lvgl_mux = NULL;   // 工程里由 app_main.c 定义

SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    return (SemaphoreHandle_t)(uintptr_t)1;   // 非 NULL 即可
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t sem, TickType_t timeout)
{
    (void)sem; (void)timeout;
    return pdTRUE;
}

BaseType_t xSemaphoreGive(SemaphoreHandle_t sem)
{
    (void)sem;
    return pdTRUE;
}

void vTaskDelay(TickType_t ticks)
{
    Sleep((DWORD)ticks);   // 1 tick = 1 ms（见 freertos/FreeRTOS.h）
}

TickType_t xTaskGetTickCount(void)
{
    return (TickType_t)GetTickCount64();
}

// ---------------------------------------------------------------------------
//  NVS 配置：一份内存里的默认值
//
//  默认值刻意选成"一眼能看出界面是否正常"的组合：
//    TEMP 页 = RPM / CLT / AFR（经典三行）
//    INFO 页 = CLT / IAT / TPS / AFR / BKT
//    单机模式（STANDALONE）——隐藏多连表的 POS 行，界面更干净
// ---------------------------------------------------------------------------
static nvs_user_cfg_t s_cfg;
static nvs_stat_t     s_stat;
static int16_t        s_chart_alarm[32];
static int            s_cfg_inited = 0;

nvs_user_cfg_t *sim_cfg_mutable(void)
{
    return &s_cfg;
}

static void sim_cfg_defaults(void)
{
    memset(&s_cfg, 0, sizeof(s_cfg));
    s_cfg.protocol            = 6;        // ISO 15765-4 11b 500k
    s_cfg.theme_cfg.theme     = 0;        // DEFAULT
    // 允许用 SIM_THEME 环境变量覆盖（--theme N 参数会设置它），方便逐套主题截图
    {
        const char *th = getenv("SIM_THEME");
        if (th) s_cfg.theme_cfg.theme = (uint8_t)atoi(th);
    }
    s_cfg.default_page        = 0;        // TEMP
    s_cfg.brightness_day      = 100;
    s_cfg.vehicle_profile_idx = 0;        // OBD2 Generic
    s_cfg.brake_temp_warn_c   = 600;
    s_cfg.oil_pressure_warn_x10 = 20;     // 2.0 bar

    s_cfg.temp_display_map[0] = 5;        // RPM
    s_cfg.temp_display_map[1] = 0;        // CLT
    s_cfg.temp_display_map[2] = 11;       // AFR

    s_cfg.info_display_map[0] = 0;        // CLT
    s_cfg.info_display_map[1] = 1;        // IAT
    s_cfg.info_display_map[2] = 4;        // TPS
    s_cfg.info_display_map[3] = 11;       // AFR
    s_cfg.info_display_map[4] = 9;        // BKT

    s_cfg.needle_source_idx   = 0;        // CLT
    s_cfg.chart_source_idx    = 8;        // OIP
    s_cfg.device_role         = 2;        // STANDALONE
    s_cfg.rpm_warn_threshold  = 6000;
    s_cfg.rpm_warn_anim_en    = 0;
    s_cfg.rpm_warn_linked_en  = 0;
    s_cfg.rc_enabled          = 0;
    s_cfg.lang                = 0;        // EN

    memset(&s_stat, 0, sizeof(s_stat));

    for (size_t i = 0; i < sizeof(s_chart_alarm) / sizeof(s_chart_alarm[0]); i++) {
        // 32767 = "未设置/关闭"。ui_disp_item.c 里写作 DISP_ITEM_ALARM_OFF，但那是
        // 该 .c 的私有宏，这里按数值写并注明。若填 0 或 -1，任何数值都会被判成
        // 超过阈值而整片变红——第一版就是这么错的。
        s_chart_alarm[i] = 32767;
    }
}

esp_err_t nvs_storage_init(void)
{
    if (!s_cfg_inited) {
        sim_cfg_defaults();
        s_cfg_inited = 1;
    }
    return ESP_OK;
}

const nvs_user_cfg_t *nvs_cfg_get(void)
{
    if (!s_cfg_inited) { sim_cfg_defaults(); s_cfg_inited = 1; }
    return &s_cfg;
}

esp_err_t nvs_cfg_set(const nvs_user_cfg_t *cfg)
{
    if (!cfg) return ESP_ERR_INVALID_ARG;
    s_cfg = *cfg;
    s_cfg_inited = 1;
    return ESP_OK;
}

int16_t nvs_chart_alarm_get(uint8_t item)
{
    return (item < sizeof(s_chart_alarm) / sizeof(s_chart_alarm[0])) ? s_chart_alarm[item] : -1;
}

void nvs_chart_alarm_set(uint8_t item, int16_t raw_threshold)
{
    if (item < sizeof(s_chart_alarm) / sizeof(s_chart_alarm[0])) {
        s_chart_alarm[item] = raw_threshold;
    }
}

// 下面几个是"界面之外"的运行时状态，模拟器只需要能存取
static uint8_t s_intro_enable  = 0;
static uint8_t s_device_position = 1;
static uint8_t s_boot_mode      = 0;

uint8_t nvs_intro_enable_get(void)          { return s_intro_enable; }
void    nvs_intro_enable_set(uint8_t en)    { s_intro_enable = en; }
uint8_t nvs_device_position_get(void)       { return s_device_position; }
void    nvs_device_position_set(uint8_t p)  { s_device_position = p ? p : 1; }
uint8_t nvs_boot_mode_get(void)             { return s_boot_mode; }
void    nvs_boot_mode_set(uint8_t m)        { s_boot_mode = m; }

const nvs_stat_t *nvs_stat_get(void)        { return &s_stat; }
nvs_stat_t nvs_stat_get_mileage(void)       { return s_stat; }
void nvs_stat_reset_trip(void)              { memset(&s_stat, 0, sizeof(s_stat)); }

void nvs_stat_update_speed(uint8_t speed_kmh, uint32_t dt_ms)
{
    (void)dt_ms;
    if (speed_kmh > s_stat.max_speed_kmh) s_stat.max_speed_kmh = speed_kmh;
}

// ---------------------------------------------------------------------------
//  BLE / ELM327：模拟器不连蓝牙，界面应显示"未连接 / NO SIGNAL"
// ---------------------------------------------------------------------------
void elm327_ble_scan_only_start(int duration_s, ble_scan_found_cb_t cb)
{
    (void)duration_s; (void)cb;
}

void elm327_ble_scan_only_stop(void) {}
void elm327_ble_connect_by_addr(const uint8_t mac[6], const char *name) { (void)mac; (void)name; }
bool elm327_ble_is_connected(void) { return false; }
void elm327_ble_disconnect(void) {}
void elm327_ble_pause_for_ota(void) {}

const char *elm327_ble_get_connected_name(void)
{
    return "";
}

// ---------------------------------------------------------------------------
//  多连表（Gauge Pair）与 ESP-NOW：模拟器里没有第二块板子，也没有无线电
//
//  这些函数只被 BLE 扫描页和 EasterEgg 页的初始化/回调用到，界面能不能显示
//  完全不依赖它们的返回值，所以给"空/未绑定"即可。
// ---------------------------------------------------------------------------
void gauge_pair_ble_scan_start(int duration_s, gauge_pair_scan_cb_t cb)
{
    (void)duration_s; (void)cb;
}

void gauge_pair_ble_scan_stop(void) {}

void gauge_pair_ble_connect(const uint8_t addr[6], const char *name, gauge_pair_result_cb_t cb)
{
    (void)addr; (void)name; (void)cb;
}

static const uint8_t s_no_mac[6] = { 0, 0, 0, 0, 0, 0 };

bool espnow_link_slave_has_data(void)                    { return false; }
const char *espnow_link_get_master_name(void)            { return ""; }
const uint8_t *espnow_link_get_bound_master_mac(void)    { return s_no_mac; }
void espnow_link_bind_master(const uint8_t mac[6])       { (void)mac; }
void espnow_link_unbind_master(void)                     {}
uint8_t espnow_master_online_slaves(void)                { return 0; }
bool espnow_link_linktest_active(void)                   { return false; }

// 以下三个是"多连表联动测试/阈值广播"，模拟器没有第二块板子
void espnow_link_pause_for_ota(void)                     {}
void espnow_link_broadcast_threshold(uint16_t thresh)    { (void)thresh; }
void espnow_link_trigger_linked_test(void)               {}
void espnow_link_apply_synced_threshold(uint16_t thresh) { (void)thresh; }

// ---------------------------------------------------------------------------
//  指针表（lv_meter）的刻度/指针句柄
//
//  它们在 ui.c 里定义，而 ui.c 不参与模拟器编译。类型是 lv_meter_* 而不是
//  lv_obj_t*，所以 gen_ui_stubs.py 覆盖不到，需要在这里单独定义。
//  为 NULL 时 Needle 页的 lv_meter_set_scale_*/set_indicator_value 会告警但不会崩。
// ---------------------------------------------------------------------------
lv_meter_scale_t     *ui_NeedleScale;
lv_meter_indicator_t *ui_NeedleIndic;

// ---------------------------------------------------------------------------
//  OTA / RS485 / OBD 缓存：模拟器里都是空操作
// ---------------------------------------------------------------------------
void ota_wifi_server_stop(void)       {}
void ota_wifi_server_release_bt(void) {}

bool ota_wifi_server_start(ota_wifi_info_t *info, ota_wifi_status_cb_t callback)
{
    (void)info; (void)callback;
    return false;   // 模拟器不启动 WiFi
}

void rs485_brake_temp_pause(void)  {}
void rs485_brake_temp_resume(void) {}

// 刹车温度传感器没有接到 PC 上，缓存清空即可
void obd_data_reset_temp_cache(void) {}

// ---------------------------------------------------------------------------
//  首帧数据：模仿 ui.c 里那个定时刷新
//
//  **这一步很关键**：页面自己只写占位文本（"RPM"/"CLT"/"--"），真正的名称/单位/
//  颜色/数值是由 ui.c 的定时器按 NVS 里的映射填进去的。而 ui.c 不参与模拟器编译，
//  所以如果什么都不做，TEMP/INFO 页会永远停在占位符上——切中英文也不会有变化，
//  看起来像"多语言失效"，其实是没数据。
//
//  这里用 ui_disp_item.c 的公开接口（名称/单位/颜色/扫表值）复刻那一次更新，
//  数值用 disp_item_sweep_value() 按比例取一个该量程内的代表值——不是真车数据，
//  但足以判断字号、对齐、颜色和中文渲染。
// ---------------------------------------------------------------------------
#define SIM_FAKE_RATIO 0.42f    // 在量程上的位置，取个中间偏左的值

static void sim_fill_value(lv_obj_t *label, disp_item_t item)
{
    if (!label) return;
    int32_t v = disp_item_sweep_value(item, SIM_FAKE_RATIO);
    disp_item_set_text(label, item, v, true);
    disp_item_set_value_color(label, item, v, true);
}

void sim_apply_temp_page(void)
{
    const nvs_user_cfg_t *cfg = nvs_cfg_get();
    for (int i = 0; i < 3; i++) {
        uint8_t item = (uint8_t)(cfg->temp_display_map[i] % DISP_ITEM_COUNT);

        if (ui_LabelTempName[i]) {
            lv_label_set_text(ui_LabelTempName[i], ui_disp_item_name(item));
            lv_obj_set_style_text_font(ui_LabelTempName[i],
                                       I18N_FONT(&ui_font_FontTypoderSize20), LV_PART_MAIN);
            lv_obj_set_style_text_color(ui_LabelTempName[i],
                                        lv_color_hex(ui_disp_item_color(item)), LV_PART_MAIN);
        }
        // 圆点与名称必须同色（这正是之前踩过的坑）
        if (ui_LabelTempDot[i]) {
            lv_obj_set_style_bg_color(ui_LabelTempDot[i],
                                      lv_color_hex(ui_disp_item_color(item)), LV_PART_MAIN);
        }
        sim_fill_value(ui_LabelTempValue[i], (disp_item_t)item);
    }
}

void sim_apply_info_page(void)
{
    const nvs_user_cfg_t *cfg = nvs_cfg_get();
    for (int i = 0; i < 5; i++) {
        uint8_t item = (uint8_t)(cfg->info_display_map[i] % DISP_ITEM_COUNT);

        if (ui_LabelInfoName[i]) {
            lv_label_set_text(ui_LabelInfoName[i], ui_disp_item_name(item));
            lv_obj_set_style_text_font(ui_LabelInfoName[i],
                                       I18N_FONT(&ui_font_FontTypoderSize20), LV_PART_MAIN);
            lv_obj_set_style_text_color(ui_LabelInfoName[i],
                                        lv_color_hex(ui_disp_item_color(item)), LV_PART_MAIN);
        }
        // INFO 页的单位是灰色，不跟随数据项颜色（和真机一致）
        if (ui_LabelInfoUnit[i]) {
            lv_label_set_text(ui_LabelInfoUnit[i], ui_disp_item_unit(item));
        }
        sim_fill_value(ui_LabelInfoValue[i], (disp_item_t)item);
    }
}

// ---------------------------------------------------------------------------
//  ui.c / ui_ext.c 里被页面调到的那几个函数
//
//  ui.c 和 ui_ext.c 依赖 BLE、ESP-NOW、OTA、开机动画……整个搬进 PC 不现实，
//  所以这里只补"页面会调用"的那几个入口。它们是纯 UI 动作，预览时可以没有效果。
//
//  注意用弱符号：这当中有几个函数**页面自己也定义了**（例如
//  ui_rpm_warn_refresh_from_nvs 就在 ui_ScreenPageRpmWarn.c 里），强定义必须
//  优先。加 weak 之后，这类重复定义会由链接器自动让位，不必逐个排查。
// ---------------------------------------------------------------------------
#define SIM_WEAK __attribute__((weak))

SIM_WEAK void ui_chart_apply_source(void) {}
SIM_WEAK void ui_needle_apply_source(void) {}
SIM_WEAK void ui_rpm_flash_test_start(void) {}
SIM_WEAK void ui_rpm_warn_refresh_from_nvs(void) {}
SIM_WEAK void ui_ext_tick(void) {}

// 设置页「恢复出厂开机动画」：真机上是把 bootmedia 分区重写成嵌入固件的出厂动画。
// 模拟器不编译 boot_media_mount.c，这里直接报成功 —— 确认后页面会调 esp_restart()，
// 即模拟器的“退出”。
SIM_WEAK bool boot_media_restore_factory(void)
{
    printf("[sim] 恢复出厂开机动画（模拟器桩，直接成功）\n");
    fflush(stdout);
    return true;
}

// 页面的事件回调不在这里：ui_globals.c（由 gen_ui_stubs.py 生成）已经用弱符号
// 统一兜底了 ui.h 里的全部 ui_event_*，重复定义会冲突。

// ---------------------------------------------------------------------------
//  背光：模拟器没有硬件，只把亮度记下来并打印，方便确认滑条确实生效
// ---------------------------------------------------------------------------
void Set_Backlight(uint8_t Light)
{
    static uint8_t last = 0xFF;
    if (Light != last) {
        last = Light;
        printf("[sim] 背光亮度 -> %u%%\n", (unsigned)Light);
        fflush(stdout);
    }
}
