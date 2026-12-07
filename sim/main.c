// ============================================================================
//  sim/main.c —— PC 模拟器入口
//
//  它做的事：
//    1. 初始化 LVGL + Win32 窗口（360×360，默认放大 2 倍）
//    2. 初始化"假 NVS"，这样界面能读到一份合理的默认配置
//    3. 按需创建各个页面（懒加载：切到哪页才建哪页，省内存）
//    4. 每帧 lv_timer_handler()，鼠标当触摸
//
//  键盘：
//    ← / →   上一页 / 下一页
//    L      中英文切换（切完会重建页面，所以中文渲染能立刻看到）
//    F      循环放大倍数 1x → 2x → 3x
//    ESC/Q  退出
//    R      重新读取默认配置并重建当前页（改了 fake 数据后按）
//
//  注意：这里**不模拟数据流**。OBD 数值全部显示为 "--"，因为模拟器没有
//  ELM327。要看"有数据"的样子，改 stubs.c 里的默认值或后续给 obd_data_cache
//  打桩（见 sim/README.md 的"下一步"）。
// ============================================================================
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "lvgl.h"

#include "ui.h"
#include "ui_i18n.h"
#include "ui_theme.h"

#include "app_sim.h"
#include "port/win32_port.h"
#include "bsp_obd_dsp/nvs_storage.h"

// ---------------------------------------------------------------------------
//  页面表
//
//  root 指向 ui.h 里的全局 lv_obj_t*，用来判断"这页是否已经建过"。
//  ui_ScreenPageThemeGauge 不在表里：它依赖 theme_engine（SPIFFS 主题包），
//  模拟器没有主题分区，建不出来。
// ---------------------------------------------------------------------------
typedef struct {
    const char *name;
    void (*init)(void);
    lv_obj_t **root;
} sim_page_t;

static const sim_page_t s_pages[] = {
    { "TEMP",        ui_ScreenPageTemp_screen_init,        &ui_ScreenPageTemp },
    { "INFO",        ui_ScreenPageInfo_screen_init,        &ui_ScreenPageInfo },
    { "CHART",       ui_ScreenPageOilPressure_screen_init, &ui_ScreenPageOilPressure },
    { "NEEDLE",      ui_ScreenPageNeedle_screen_init,      &ui_ScreenPageNeedle },
    { "GEAR",        ui_ScreenPageGear_screen_init,        &ui_ScreenPageGear },
    { "RPM",         ui_ScreenPageRpm_screen_init,         &ui_ScreenPageRpm },
    { "SPEED",       ui_ScreenPageSpeed_screen_init,       &ui_ScreenPageSpeed },
    { "SETTINGS",    ui_ScreenPageSettings_screen_init,    &ui_ScreenPageSettings },
    { "MULTIGAUGE",  ui_ScreenPageMultiGauge_screen_init,  &ui_ScreenPageMultiGauge },
    { "TEMP-CFG",    ui_ScreenPageTempCustom_screen_init,  &ui_ScreenPageTempCustom },
    { "INFO-CFG",    ui_ScreenPageInfoCustom_screen_init,  &ui_ScreenPageInfoCustom },
    { "NEEDLE-CFG",  ui_ScreenPageNeedleConfig_screen_init,&ui_ScreenPageNeedleConfig },
    { "CHART-CFG",   ui_ScreenPageChartConfig_screen_init, &ui_ScreenPageChartConfig },
    { "CHART-ALARM", ui_ScreenPageChartAlarm_screen_init,  &ui_ScreenPageChartAlarm },
    { "RPM-WARN",    ui_ScreenPageRpmWarn_screen_init,     &ui_ScreenPageRpmWarn },
    { "OIL-WARN",    ui_ScreenPageOilWarn_screen_init,     &ui_ScreenPageOilWarn },
    { "BLE-SCAN",    ui_ScreenPageBLEScan_screen_init,     &ui_ScreenPageBLEScan },
    { "PROTOCOL",    ui_ScreenPageODBProtocal_screen_init, &ui_ScreenPageODBProtocal },
    { "OTA",         ui_ScreenPageOTAMode_screen_init,     &ui_ScreenPageOTAMode },
    { "EASTEREGG",   ui_ScreenPageEasterEgg_screen_init,   &ui_ScreenPageEasterEgg },
    { "LOGO",        ui_ScreenPageLogo_screen_init,        &ui_ScreenPageLogo },
    { "INTRO",       ui_ScreenPageIntro_screen_init,       &ui_ScreenPageIntro },
};

#define PAGE_COUNT ((int)(sizeof(s_pages) / sizeof(s_pages[0])))

static int        s_page_idx = 0;
static lv_obj_t  *s_blank    = NULL;   // 重建页面时用来"接住"当前显示

// esp_restart()：模拟器不重启芯片，直接请求退出
void esp_restart(void)
{
    printf("[sim] esp_restart() 被调用 —— 模拟器退出。\n");
    fflush(stdout);
    win32_port_quit();
}

// ---------------------------------------------------------------------------
//  建页 / 删页
// ---------------------------------------------------------------------------
static void page_ensure_built(int idx)
{
    const sim_page_t *p = &s_pages[idx];
    if (*(p->root) == NULL) {
        p->init();
    }
}

static void page_destroy_all(void)
{
    // 先把显示切到一张空白页，再删，否则 LVGL 正在用的 screen 被删会出问题
    if (s_blank == NULL) {
        s_blank = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(s_blank, lv_color_black(), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(s_blank, LV_OPA_COVER, LV_PART_MAIN);
    }
    lv_scr_load(s_blank);

    for (int i = 0; i < PAGE_COUNT; i++) {
        if (*(s_pages[i].root) != NULL) {
            lv_obj_del(*(s_pages[i].root));
            *(s_pages[i].root) = NULL;
        }
    }
}

static void page_show(int idx)
{
    if (idx < 0) idx = PAGE_COUNT - 1;
    if (idx >= PAGE_COUNT) idx = 0;
    s_page_idx = idx;

    page_ensure_built(idx);

    // 页面建好后补一次"首帧数据"。真实固件里这是 ui.c 的定时器干的活；
    // 模拟器不编译 ui.c，所以在这里显式补一次，否则名称/单位/数值都是占位符。
    if (*(s_pages[idx].root) == ui_ScreenPageTemp) {
        sim_apply_temp_page();
    } else if (*(s_pages[idx].root) == ui_ScreenPageInfo) {
        sim_apply_info_page();
    }

    if (*(s_pages[idx].root) != NULL) {
        lv_scr_load(*(s_pages[idx].root));
    }

    // 窗口标题固定为纯 ASCII 的简单名字：窗口标题在 Windows 上要走 ANSI/Unicode
    // 两套 API，混进中文容易乱码或截断，而它只是调试信息，不值得为它折腾。
    // 当前页/语言改为打印到控制台（控制台已设成 UTF-8，中文能正常显示）。
    printf("[sim] [%d/%d] %s  语言=%s\n",
           idx + 1, PAGE_COUNT, s_pages[idx].name,
           ui_i18n_get() == LANG_ZH ? "中文" : "English");
    fflush(stdout);
}

// ---------------------------------------------------------------------------
//  命令行
// ---------------------------------------------------------------------------
static void print_usage(void)
{
    printf("用法: obd_sim.exe [选项]\n\n");
    printf("  --page N        启动时显示第 N 页（从 1 开始）\n");
    printf("  --page NAME     按名字打开页面，例如 --page settings\n");
    printf("  --lang en|zh    界面语言（默认 en）\n");
    printf("  --scale N       窗口放大倍数 1~6（默认 2）\n");
    printf("  --theme N       主题槽位号（0=default 1=amber 2=ocean 3=bmw 4=bmwmodern 5=neon 6=ice）\n");
    printf("  --screenshot P  渲染若干帧后把整屏存成 BMP 到 P，然后退出\n");
    printf("  --list          列出所有页面后退出\n\n");
    printf("页面列表:\n");
    for (int i = 0; i < PAGE_COUNT; i++) {
        printf("  %2d  %s\n", i + 1, s_pages[i].name);
    }
    printf("\n按键: ←/→ 翻页   L 中英切换   F 缩放   R 重建当前页   ESC/Q 退出\n");
}

static int find_page_by_name(const char *name)
{
    for (int i = 0; i < PAGE_COUNT; i++) {
        if (_stricmp(s_pages[i].name, name) == 0) return i;
    }
    return -1;
}

int main(int argc, char **argv)
{
    int start_page = 0;
    int want_zh    = 0;
    const char *shot_path = NULL;
    int shot_frames = 12;

    // ---- 先处理命令行（页面表是编译期常量，这里可以直接用）----
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--list") == 0) {
            print_usage();
            return 0;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage();
            return 0;
        } else if (strcmp(argv[i], "--page") == 0 && i + 1 < argc) {
            const char *v = argv[++i];
            int by_name = find_page_by_name(v);
            if (by_name >= 0) {
                start_page = by_name;
            } else {
                int n = atoi(v);
                if (n >= 1 && n <= PAGE_COUNT) start_page = n - 1;
                else { fprintf(stderr, "无效页面: %s\n", v); return 2; }
            }
        } else if (strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
            const char *v = argv[++i];
            if (_stricmp(v, "zh") == 0 || _stricmp(v, "cn") == 0) want_zh = 1;
            else if (_stricmp(v, "en") == 0) want_zh = 0;
            else { fprintf(stderr, "无效语言: %s（en|zh）\n", v); return 2; }
        } else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
            // win32_port_init() 会读环境变量，这里转成环境变量最省事
            char buf[8];
            _snprintf(buf, sizeof(buf), "%d", atoi(argv[++i]));
            _putenv_s("SIM_SCALE", buf);
        } else if (strcmp(argv[i], "--theme") == 0 && i + 1 < argc) {
            // 主题槽位号（对应 themes/registry.txt 的第一列）
            char buf[8];
            _snprintf(buf, sizeof(buf), "%d", atoi(argv[++i]));
            _putenv_s("SIM_THEME", buf);
        } else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            // 渲染若干帧后存成 BMP 并退出，便于无人工干预地检查效果
            shot_path = argv[++i];
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                shot_frames = atoi(argv[++i]);
                if (shot_frames < 3) shot_frames = 3;
            }
        } else {
            fprintf(stderr, "未知参数: %s\n", argv[i]);
            print_usage();
            return 2;
        }
    }

    // ---- LVGL + 窗口 ----
    lv_init();
    win32_port_init();

    // ---- 假 NVS / 主题 / 语言 ----
    nvs_storage_init();

    nvs_user_cfg_t *cfg = sim_cfg_mutable();
    cfg->lang = want_zh ? LANG_ZH : LANG_EN;

    ui_i18n_init();   // 从（假）NVS 读语言
    ui_theme_init();

    printf("[sim] 页面 %d 个, 语言=%s, 缩放=%dx\n",
           PAGE_COUNT, ui_i18n_get() == LANG_ZH ? "中文" : "English",
           win32_port_scale());
    printf("[sim] 按键: ←/→ 翻页  L 中英  F 缩放  R 重建  ESC/Q 退出\n");
    fflush(stdout);

    page_show(start_page);

    // ---- 截图模式：渲染若干帧后存盘退出（用于自动检查渲染结果）----
    if (shot_path) {
        for (int i = 0; i < shot_frames; i++) {
            lv_tick_inc(16);
            lv_timer_handler();
            Sleep(10);
        }
        if (win32_port_save_bmp(shot_path)) {
            printf("[sim] 已保存截图: %s\n", shot_path);
        } else {
            fprintf(stderr, "[sim] 截图保存失败: %s\n", shot_path);
        }
        fflush(stdout);
        return 0;
    }

    // ---- 主循环 ----
    uint32_t last = GetTickCount();
    int running = 1;
    while (running && win32_port_pump() && !win32_port_should_quit()) {
        uint32_t now = GetTickCount();
        uint32_t dt  = now - last;
        last = now;
        if (dt > 100) dt = 100;      // 窗口拖动/最小化后别一次补太多
        lv_tick_inc(dt);

        lv_timer_handler();

        // ---- 键盘 ----
        int key = win32_port_take_key();
        if (key) {
            switch (key) {
                case VK_LEFT:  page_show(s_page_idx - 1); break;
                case VK_RIGHT: page_show(s_page_idx + 1); break;

                case 'L': {
                    // 语言切换：ui_i18n_set 会写（假）NVS 并更新内部语言状态；
                    // 已建好的页面里文字不会自动变，所以整批重建。
                    ui_lang_t next = (ui_i18n_get() == LANG_ZH) ? LANG_EN : LANG_ZH;
                    ui_i18n_set(next);
                    int keep = s_page_idx;
                    page_destroy_all();
                    page_show(keep);
                    printf("[sim] 语言 -> %s（已重建页面）\n",
                           next == LANG_ZH ? "中文" : "English");
                    fflush(stdout);
                    break;
                }

                case 'F': {
                    int s = win32_port_scale() + 1;
                    if (s > 3) s = 1;
                    printf("[sim] 缩放改为 %dx —— 重新运行程序生效（窗口尺寸在创建时决定）\n", s);
                    fflush(stdout);
                    break;
                }

                case 'R': {
                    int keep = s_page_idx;
                    page_destroy_all();
                    page_show(keep);
                    printf("[sim] 已重建页面 %s\n", s_pages[keep].name);
                    fflush(stdout);
                    break;
                }

                case VK_ESCAPE:
                case 'Q':
                    running = 0;
                    break;

                default:
                    break;
            }
        }

        Sleep(5);
    }

    printf("[sim] 退出。\n");
    return 0;
}
