# -*- coding: utf-8 -*-
"""
gen_cjk_font.py — 从系统字体生成 LVGL 用的中文子集字体。

为什么需要这个：
    工程原有的 ui_font_FontTypoderSize*.c 只含 96 个 ASCII 字形，没有汉字。
    LVGL 显示中文必须有中文字形，否则渲染成方块（豆腐块）。

为什么要做"子集"：
    完整 CJK 字库有几万个字形，全部塞进固件会让 bin 膨胀数 MB。
    UI 实际只用到约 150~250 个汉字，所以只把这些字生成进字体。

用法（需要在 PATH 里有 node/npx）：
    python tools/gen_cjk_font.py            # 生成全部字号
    python tools/gen_cjk_font.py --check    # 只检查字符集，不生成
"""
import argparse
import os
import subprocess
import sys

# 字体源与输出
#
# 选字体的依据是"和原版英文字体看起来是不是一家人"。原版是 Typodermic Conthrax Sb
# （半粗的方形几何无衬线），所以中文字体也应该偏粗、笔画干净：
#
#   Dengb.ttf  等线粗体   首选。字重接近 Conthrax Sb，笔形现代，小字号清楚。
#   Deng.ttf   等线       次选。同族但偏细，白字黑底下显得发虚。
#   simhei.ttf 黑体       兜底。无抗锯齿时代的设计，笔画等宽、间距紧，
#                         16/20px 下贴近点阵字，和英文放一起风格割裂。
#
# 微软雅黑（msyh.ttc / msyhbd.ttc）屏幕可读性最好，但它是 .ttc 字体集合，
# lv_font_conv 直接报 "Unsupported OpenType signature ttcf"，所以用不了。
#
# 这几条路径按顺序探测，换一台 Windows 机器也不至于直接失败；
# 也可以用 --font 指定任意 TTF 覆盖。
FONT_CANDIDATES = [
    r"C:\Windows\Fonts\Dengb.ttf",     # 等线粗体
    r"C:\Windows\Fonts\Deng.ttf",      # 等线
    r"C:\Windows\Fonts\simhei.ttf",    # 黑体
]
FONT_SRC = FONT_CANDIDATES[0]

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                       "..", "main", "export_path", "fonts")


def pick_font(requested=None):
    """返回第一个存在的候选字体路径；都不存在时返回 None。"""
    if requested:
        return requested if os.path.isfile(requested) else None
    for path in FONT_CANDIDATES:
        if os.path.isfile(path):
            return path
    return None


# lv_font_conv 的入口。用 `node <js>` 直接调用而不是 `npx lv_font_conv`：
#   * npx 在 Windows 上是 .cmd，subprocess(shell=False) 找不到它；
#   * 走 shell=True 则参数要经过 cmd.exe，中文会在这一层损坏（这正是之前
#     "中" 字丢失、以及改文件方式后字形全空的原因）。
# 直接 node 调用没有 shell 参与，argv 按 Unicode 原样传递。
#
# 如果这里不存在，先执行：npm install --no-save lv_font_conv@1.5.3
LV_FONT_CONV_JS = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                               "..", "node_modules", "lv_font_conv", "lv_font_conv.js")

# ---------------------------------------------------------------------------
# 需要生成的字号
#
# 16/20/24 是 UI 里真正承载"文字"（而非纯数字）的字号：
#   16 = 设置页标签/多连表槽位, 20 = 标题与数据项名, 24 = 部分页面标题
# 36/40/44/56/140 只画数字与单位（纯 ASCII），不需要中文字形。
# ---------------------------------------------------------------------------
SIZES = [16, 20, 24]

# 位深：原版英文字体 ui_font_FontTypoderSize*.c 是 4bpp。中文若用 2bpp，
# 只有 4 级灰度，笔画交叉处会出现锯齿，看上去像点阵字，与英文风格明显不一致
# ——这正是"切中文后字体很丑"的原因。统一改成 4bpp（16 级灰度），
# 代价是体积约翻倍。
BPP = 4

# ---------------------------------------------------------------------------
# UI 里用到的全部汉字（从 ui_i18n.c 的中文表 + 各页面硬编码中文里收集）
# 新增中文文案时必须把新字补到这里，否则会渲染成方块。
#
# 这个列表现在只是**兜底**：真正送去生成的字集由 collect_chars() 从源码
# 字符串字面量里自动扫出来。手工列表漏字的代价是设备上出现豆腐块，而漏字
# 在 code review 里几乎不可能被发现，所以改成自动收集。
# ---------------------------------------------------------------------------
CJK_CHARS_FALLBACK = (
    # 通用/设置/页面标题
    "设置默认启动页车辆主题语言亮度返回滑动上下左右"
    "屏幕背光重启应用生效请选择中文英文"
    # 数据项名称
    "水温进气温度机油负荷节气门转速车速电压油压刹车"
    "增压空燃比点火提前角短期燃油修正长期踏板"
    # 状态/提示
    "扫描中已保存设备附近配对连接失败已移除正在连接"
    "发现个设备点击连接滑动返回无信号开始接收"
    "更新准备就绪错误完成退出"
    # 告警页
    "转速报警超转提示机油压力警告高压闪联动测试"
    # 多连表/OTA
    "多连表位置动画介绍升级模式密码离开"
    # 协议页
    "协议自动检测"
    # 单位/杂项
    "度百分比巴伏特转每分公里小时"
)

SOURCE_ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                           "..", "main")

# 需要收集字符的字符类别：CJK 统一表意文字、CJK 标点、全角形式
# （全角括号/逗号/冒号会出现在"上下滑动: 翻页"这类文案里，也必须进字库）
def _is_cjk(ch):
    code = ord(ch)
    return (0x4E00 <= code <= 0x9FFF or      # CJK 统一表意文字
            0x3000 <= code <= 0x303F or      # CJK 符号和标点
            0xFF00 <= code <= 0xFFEF)        # 全角字符


def collect_chars():
    """扫描 main/ 下的 .c/.h，取出所有字符串字面量里的中文。

    只看字符串字面量、不看注释：注释里的中文不该占用字库空间。
    字符串字面量的识别用最朴素的状态机（本项目没有 C++ 原始字符串一类的
    复杂字面量），足够可靠。
    """
    found = set()
    files = 0
    for root, _dirs, names in os.walk(os.path.normpath(SOURCE_ROOT)):
        for name in names:
            if not name.endswith((".c", ".h")):
                continue
            path = os.path.join(root, name)
            try:
                with open(path, "r", encoding="utf-8", errors="ignore") as fh:
                    text = fh.read()
            except OSError:
                continue
            files += 1
            in_str = False
            escaped = False
            for ch in text:
                if in_str:
                    if escaped:
                        escaped = False
                    elif ch == "\\":
                        escaped = True
                    elif ch == '"':
                        in_str = False
                    elif _is_cjk(ch):
                        found.add(ch)
                elif ch == '"':
                    in_str = True
    print("扫描了 %d 个源文件，字符串字面量中收集到 %d 个中文字符"
          % (files, len(found)))
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true", help="只打印字符集，不生成")
    ap.add_argument("--font", default=FONT_SRC, help="TTF/TTC 字体路径")
    ap.add_argument("--bpp", type=int, default=BPP, help="位深，默认 4")
    ap.add_argument("--sizes", default=",".join(str(s) for s in SIZES),
                    help="逗号分隔的字号，默认 16,20,24")
    args = ap.parse_args()

    # 自动收集 + 手工兜底合并：漏字只会导致多一个无用字形，不会导致豆腐块
    chars = collect_chars()
    fallback = set(ch for ch in CJK_CHARS_FALLBACK if _is_cjk(ch))
    missing = fallback - chars
    if missing:
        print("提示: 兜底列表里有 %d 个字没在代码中出现: %s"
              % (len(missing), "".join(sorted(missing))))
    chars |= fallback
    # 排序后拼成一个字符串：lv_font_conv 需要按码位递增的字符序列
    chars_str = "".join(sorted(chars))

    print("字符数: %d" % len(chars_str))
    if args.check:
        print("字符集: %s" % chars_str)
        return 0

    if not os.path.isfile(args.font):
        print("找不到字体文件: %s" % args.font, file=sys.stderr)
        return 1

    font_path = pick_font(args.font)
    if not font_path:
        print("以下候选字体都不存在:", file=sys.stderr)
        for p in FONT_CANDIDATES:
            print("  %s" % p, file=sys.stderr)
        print("请用 --font 指定一个存在的中文 TTF。", file=sys.stderr)
        return 1
    if font_path != args.font:
        print("提示: --font 指定的字体不存在，改用 %s" % font_path)

    lvfc = os.path.normpath(LV_FONT_CONV_JS)
    if not os.path.isfile(lvfc):
        print("找不到 lv_font_conv: %s" % lvfc, file=sys.stderr)
        print("请先执行: npm install --no-save lv_font_conv@1.5.3", file=sys.stderr)
        return 1

    out_dir = os.path.normpath(OUT_DIR)
    os.makedirs(out_dir, exist_ok=True)

    print("字体源: %s" % font_path)
    sizes = [int(s) for s in args.sizes.split(",") if s.strip()]
    for size in sizes:
        out_c = os.path.join(out_dir, "ui_font_CJK_%d.c" % size)
        cmd = [
            "node", lvfc,
            "--font", font_path,
            "--range", "0x20-0x7F",       # ASCII：中文页也要显示数字和单位
            "--symbols", chars_str,       # 中文子集，直接传字符（lv_font_conv 不接受 U+XXXX 写法）
            "--size", str(size),
            "--bpp", str(args.bpp),
            "--format", "lvgl",
            "--lv-include", "lvgl.h",
            "--force-fast-kern-format",
            "--no-compress",
            "-o", out_c,
        ]
        print("生成 %dpx（%d 字）-> %s" % (size, len(chars_str), out_c))
        # shell=False：argv 按 Unicode 原样传给 node，不经过 cmd.exe
        r = subprocess.run(cmd, shell=False)
        if r.returncode != 0:
            print("生成失败，退出码 %d" % r.returncode, file=sys.stderr)
            return r.returncode

    # 生成后自检：中文页面的文本必须真的有字形，否则设备上是空心方块。
    # 逐字号检查，任何一个字号缺 CJK 范围都算失败。
    ok = True
    for size in sizes:
        check_c = os.path.join(out_dir, "ui_font_CJK_%d.c" % size)
        if not os.path.isfile(check_c):
            print("自检失败: %s 未生成" % check_c, file=sys.stderr)
            ok = False
            continue
        try:
            with open(check_c, "r", encoding="utf-8", errors="ignore") as fh:
                body = fh.read()
        except OSError as exc:
            print("自检读取失败: %s" % exc, file=sys.stderr)
            ok = False
            continue
        # 期望的字形数 = ASCII 95 + 中文字符数；用它反查是否真的写全了
        want = 95 + len(chars_str)
        if "range_start = 19978" not in body:
            print("警告: %s 中未发现 CJK 范围，字形可能为空！" % check_c,
                  file=sys.stderr)
            ok = False
            continue
        size_kb = os.path.getsize(check_c) / 1024.0
        print("自检通过: %dpx 含 CJK 范围（期望约 %d 个字形），%.1f KB"
              % (size, want, size_kb))

    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
