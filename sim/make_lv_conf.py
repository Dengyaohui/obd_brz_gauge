# -*- coding: utf-8 -*-
"""从 LVGL 官方 lv_conf_template.h 生成模拟器用的 lv_conf.h。

为什么用脚本而不是手写：
    lv_conf.h 有 800 多行、几百个开关，手写几乎必然漏项；而直接复制模板又需要
    改开头那个 `#if 0` 以及十几个和我们相关的开关。脚本化之后，LVGL 升级时
    重新跑一次即可，改了什么一目了然。

用法：
    python sim/make_lv_conf.py
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TEMPLATE = os.path.join(ROOT, "managed_components", "lvgl__lvgl", "lv_conf_template.h")
OUTPUT = os.path.join(HERE, "lv_conf.h")

# (正则, 替换值, 说明)
PATCHES = [
    (r"^#if 0 /\*Set it to \"1\" to enable content\*/",
     "#if 1 /* PC 模拟器：启用这份配置 */",
     "打开配置开关（模板默认是 #if 0）"),

    # 颜色深度必须和板上一致，否则预览的颜色不能当真
    (r"^#define LV_COLOR_DEPTH\s+\d+.*$",
     "#define LV_COLOR_DEPTH 16   /* 与板上 CONFIG_LV_COLOR_DEPTH 一致 */",
     "颜色深度 16（RGB565）"),

    # 内存池：模拟器有几百 MB 可用，给足 2MB，避免大图/多页面时分配失败
    # 注意模板里这一行在 #if 块内是**缩进**写的，所以正则要允许前导空白，
    # 否则会静默匹配不到（第一版就是这么漏掉的）。
    (r"^[ \t]*#define LV_MEM_SIZE\s+.*$",
     "#define LV_MEM_SIZE (2048U * 1024U)   /* 模拟器不缺内存，给足 */",
     "LVGL 内存池 2MB"),

    # 默认字体：LVGL 内部控件（roller 未设字体时等）会用到
    (r"^#define LV_FONT_MONTSERRAT_14\s+\d+.*$",
     "#define LV_FONT_MONTSERRAT_14 1",
     "启用默认字体 montserrat_14"),

    # 日志打出来方便定位"某页没显示"这类问题
    (r"^#define LV_USE_LOG\s+\d+.*$",
     "#define LV_USE_LOG 1",
     "启用 LVGL 日志"),

    # tick 由 main.c 每帧调用 lv_tick_inc() 提供，不用自定义源
    (r"^#define LV_TICK_CUSTOM\s+\d+.*$",
     "#define LV_TICK_CUSTOM 0",
     "tick 由主循环注入"),
]

# 这些如果模板里已经是 0 就不动，只是确认一下
EXPECT_ZERO = [
    "LV_USE_GPU_SDL", "LV_USE_GPU_VG_LITE", "LV_USE_DEMO_WIDGETS",
    "LV_USE_DEMO_BENCHMARK", "LV_USE_DEMO_STRESS", "LV_USE_SDL",
]


def main():
    if not os.path.isfile(TEMPLATE):
        print("找不到模板: %s" % TEMPLATE, file=sys.stderr)
        print("请确认 managed_components/lvgl__lvgl 存在（首次编译时会自动下载）。",
              file=sys.stderr)
        return 1

    with open(TEMPLATE, "r", encoding="utf-8", errors="ignore") as fh:
        text = fh.read()

    lines = text.splitlines()
    applied = []

    for pattern, replacement, desc in PATCHES:
        rx = re.compile(pattern, re.MULTILINE)
        new_text, n = rx.subn(replacement, text, count=1)
        if n == 0:
            print("警告: 未匹配到 —— %s" % desc, file=sys.stderr)
        else:
            applied.append(desc)
        text = new_text

    # 确认那些应当关闭的开关
    for name in EXPECT_ZERO:
        m = re.search(r"^#define %s\s+(\d+)" % name, text, re.MULTILINE)
        if m and m.group(1) != "0":
            print("警告: %s 不是 0（模板变化？）" % name, file=sys.stderr)

    header = (
        "// ============================================================================\n"
        "//  lv_conf.h —— 由 sim/make_lv_conf.py 从 LVGL 模板生成，请勿手工编辑。\n"
        "//\n"
        "//  这是 **PC 模拟器专用** 的 LVGL 配置；板上那份配置走 ESP-IDF Kconfig\n"
        "//  (sdkconfig 里的 CONFIG_LV_*)，两者互不影响。\n"
        "//\n"
        "//  重新生成: python sim/make_lv_conf.py\n"
        "// ============================================================================\n"
    )

    with open(OUTPUT, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(header + text + "\n")

    print("已生成 %s" % OUTPUT)
    for desc in applied:
        print("  ✔ %s" % desc)
    return 0


if __name__ == "__main__":
    sys.exit(main())
