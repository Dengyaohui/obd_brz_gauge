# ============================================================================
#  sim/CMakeLists.txt —— PC 模拟器（Windows / MinGW-w64）
#
#  编译的东西分三层：
#    1. LVGL 本体（直接编 managed_components 里那份源码，版本和板上完全一致）
#    2. 工程真实的界面代码（screens/、字体、图片、i18n…）——一行都不改
#    3. 模拟器自己的：main.c + Win32 端口 + ESP-IDF 替身(stubs)
#
#  这里**不编译** ui.c / ui_ext.c：它们依赖 BLE、ESP-NOW、OTA、开机动画，
#  属于"业务逻辑"而不是"界面绘制"。被页面调用的那几个入口在 stubs.c 里补空实现。
# ============================================================================
cmake_minimum_required(VERSION 3.16)
project(obd_sim C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(ROOT_DIR     ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(UI_DIR       ${ROOT_DIR}/main/export_path)
set(LVGL_DIR     ${ROOT_DIR}/managed_components/lvgl__lvgl)

if(NOT EXISTS "${LVGL_DIR}/lvgl.h")
    message(FATAL_ERROR
        "找不到 LVGL：${LVGL_DIR}\n"
        "managed_components 不进仓库，需要先在工程根目录执行一次\n"
        "    tools\\idf.ps1 build\n"
        "编译会顺带把 LVGL 组件下载下来。")
endif()

# ---- LVGL 本体 -------------------------------------------------------------
file(GLOB_RECURSE LVGL_SOURCES "${LVGL_DIR}/src/*.c")

# ---- 工程界面代码 ----------------------------------------------------------
file(GLOB UI_SCREENS "${UI_DIR}/screens/*.c")
# ThemeGauge 走 theme_engine（SPIFFS 主题分区），模拟器没有主题分区
list(FILTER UI_SCREENS EXCLUDE REGEX "ui_ScreenPageThemeGauge\\.c$")

set(PROJECT_SOURCES
    ${UI_SCREENS}
    ${UI_DIR}/ui_helpers.c
    ${UI_DIR}/ui_theme.c
    ${UI_DIR}/ui_theme_generated.c
    ${UI_DIR}/ui_disp_item.c
    ${UI_DIR}/ui_i18n.c
    ${UI_DIR}/images/ui_img_pngblackear_png.c
    ${ROOT_DIR}/main/app_obd_dsp/vehicle_profiles.c
)

# 界面用到的字体：原版 Typodermic 各字号 + 中文子集
foreach(sz 16 20 24 36 40 44 56 140)
    list(APPEND PROJECT_SOURCES ${UI_DIR}/fonts/ui_font_FontTypoderSize${sz}.c)
endforeach()
foreach(sz 16 20 24)
    list(APPEND PROJECT_SOURCES ${UI_DIR}/fonts/ui_font_CJK_${sz}.c)
endforeach()

# ---- 模拟器自身 ------------------------------------------------------------
set(SIM_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/port/win32_port.c
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs/stubs.c
    # 由 gen_ui_stubs.py 生成：ui.h 里声明的对象/回调的弱符号兜底
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs/ui_globals.c
)

add_executable(obd_sim ${SIM_SOURCES} ${PROJECT_SOURCES} ${LVGL_SOURCES})

target_include_directories(obd_sim PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}          # lv_conf.h
    # stubs 必须排在 main 之前：它用同名头文件"遮蔽" ESP-IDF 的 esp_*.h 等
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${CMAKE_CURRENT_SOURCE_DIR}/port
    ${LVGL_DIR}
    ${ROOT_DIR}/main
    ${UI_DIR}
)

# 让 LVGL 用我们这份 lv_conf.h（否则它会去找 ../lv_conf.h）
target_compile_definitions(obd_sim PRIVATE LV_CONF_INCLUDE_SIMPLE)

# 强制注入兼容层：工程代码用到 strlcat()，而 Windows UCRT 没有提供。
# 用 -include 而不是改工程源码，保证 main/ 下的代码可以一行不动。
target_compile_options(obd_sim PRIVATE
    "-include${CMAKE_CURRENT_SOURCE_DIR}/stubs/sim_compat.h"
)

# 工程代码里有些未使用参数/寄存器宏，模拟器构建不必为此刷屏
target_compile_options(obd_sim PRIVATE
    -Wall
    -Wno-unused-parameter
    -Wno-sign-compare
    -Wno-unused-variable
    -Wno-missing-field-initializers
)

# Win32 窗口/GDI
target_link_libraries(obd_sim PRIVATE gdi32 user32)
