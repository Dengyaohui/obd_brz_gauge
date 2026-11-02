# -*- coding: utf-8 -*-
"""从 ui.h 生成模拟器需要的"弱符号"兜底定义。

背景：
    这个工程是 SquareLine Studio 生成的，**页面对象的定义（lv_obj_t *ui_XXX;）和
    所有事件回调（ui_event_xxx）都写在 ui.c 里**，而 ui.c 依赖 BLE / ESP-NOW /
    OTA / 开机动画，没法整体搬进 PC 模拟器。

    于是模拟器编译 screens/*.c 时，这些符号就"有声明、无定义"，链接直接失败。

为什么用弱符号而不是手写一份清单：
    __attribute__((weak)) 的定义在**存在强定义时会被自动丢弃**。所以这里可以把
    ui.h 里的所有外部符号一次性全部兜底：
      * 某个符号如果真的由某个 screens/*.c 定义（例如 ui_LabelTempValue[]），
        强定义生效，弱定义被忽略，不会重复定义报错；
      * 某符号确实缺失（例如 ui_ScreenPageTemp、ui_event_gear_background），
        弱定义顶上，模拟器能跑起来。
    这样 ui.h 增删页面时，重新跑一次本脚本即可，不需要人工维护清单。

用法：
    python sim/gen_ui_stubs.py
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
UI_H = os.path.join(ROOT, "main", "export_path", "ui.h")
OUT = os.path.join(HERE, "stubs", "ui_globals.c")


def main():
    if not os.path.isfile(UI_H):
        print("找不到 %s" % UI_H, file=sys.stderr)
        return 1

    with open(UI_H, "r", encoding="utf-8", errors="ignore") as fh:
        text = fh.read()

    # extern lv_obj_t * name;        或   extern lv_obj_t * name[3];
    obj_re = re.compile(r"^extern\s+lv_obj_t\s*\*\s*(\w+)\s*(\[\s*(\d*)\s*\])?\s*;",
                        re.MULTILINE)
    objs = []
    seen_obj = set()
    for m in obj_re.finditer(text):
        name = m.group(1)
        if name in seen_obj:
            # ui.h 里有重复声明（历史遗留），同一编译单元定义两次会报 redefinition
            continue
        seen_obj.add(name)
        is_array = m.group(2) is not None
        size = m.group(3) or ""
        objs.append((name, is_array, size))

    # void ui_event_xxx(lv_event_t * e);
    evt_re = re.compile(r"^void\s+(ui_event_\w+)\s*\(\s*lv_event_t\s*\*\s*\w*\s*\)\s*;",
                        re.MULTILINE)
    events = []
    seen_evt = set()
    for m in evt_re.finditer(text):
        name = m.group(1)
        if name in seen_evt:
            continue
        seen_evt.add(name)
        events.append(name)

    lines = []
    lines.append("// ============================================================================")
    lines.append("//  sim/stubs/ui_globals.c —— 由 sim/gen_ui_stubs.py 生成，请勿手工编辑。")
    lines.append("//")
    lines.append("//  用弱符号兜底 ui.h 里声明、但定义在 ui.c（模拟器不编译）中的对象与回调。")
    lines.append("//  弱定义在有强定义时会被链接器自动丢弃，所以不会和 screens/*.c 冲突。")
    lines.append("//")
    lines.append("//  重新生成: python sim/gen_ui_stubs.py")
    lines.append("// ============================================================================")
    lines.append("")
    lines.append('#include "ui.h"')
    lines.append("")
    lines.append("#if defined(__GNUC__)")
    lines.append("#  define SIM_WEAK __attribute__((weak))")
    lines.append("#else")
    lines.append("#  define SIM_WEAK")
    lines.append("#endif")
    lines.append("")
    lines.append("// ---- 页面 / 标签对象 ----------------------------------------------------")
    for name, is_array, size in objs:
        if is_array:
            dim = size if size else "1"
            lines.append("SIM_WEAK lv_obj_t *%s[%s];" % (name, dim))
        else:
            lines.append("SIM_WEAK lv_obj_t *%s;" % name)

    lines.append("")
    lines.append("// ---- 事件回调（模拟器里一律空实现）------------------------------------")
    for name in events:
        lines.append("SIM_WEAK void %s(lv_event_t *e) { (void)e; }" % name)

    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(lines) + "\n")

    print("已生成 %s" % OUT)
    print("  lv_obj_t 对象: %d 个（其中数组 %d 个）"
          % (len(objs), sum(1 for _, a, _ in objs if a)))
    print("  事件回调    : %d 个" % len(events))
    return 0


if __name__ == "__main__":
    sys.exit(main())
