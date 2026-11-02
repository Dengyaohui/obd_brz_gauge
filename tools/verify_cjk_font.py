# -*- coding: utf-8 -*-
"""
verify_cjk_font.py — 校验生成的 LVGL 中文字体是否覆盖了源码里用到的每个字。

为什么单独做这个校验：
    lv_font_conv 的参数要经过 Windows 的进程创建路径传到 node，中文在那个环节
    极易损坏（曾经用 npx + shell=True 导致整批汉字丢失、"中"字消失）。生成脚本
    自己报的"字符数"来自 Python 侧，无法证明 node 真的收到了这些字。
    这里反过来从**生成出来的 .c 文件**里把字形码位解析出来，与源码字符集比对，
    才能真正证明设备上不会出现豆腐块。

用法:
    python tools/verify_cjk_font.py            # 校验全部字号
    python tools/verify_cjk_font.py --size 20
"""
import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_cjk_font import collect_chars, CJK_CHARS_FALLBACK, _is_cjk  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
FONT_DIR = os.path.normpath(os.path.join(HERE, "..", "main", "export_path", "fonts"))


def parse_unicode_list(body, name):
    """取出形如 `static const uint16_t unicode_list_1[] = { 0x0, 0x1, ... };` 的内容。

    返回该数组里的 uint16 值列表。lv_font_conv 对 sparse cmap 会写一个相对码位
    的列表（相对 range_start），因此还要加上 range_start 才是真正的码位。
    """
    m = re.search(r"static const uint16_t %s\[\]\s*=\s*\{(.*?)\};" % re.escape(name),
                  body, re.S)
    if not m:
        return None
    return [int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]+)", m.group(1))]


def glyph_codepoints(body):
    """返回字体覆盖的全部 Unicode 码位集合。

    字体有两段 cmap：
      1) FORMAT0_TINY：range_start + range_length，覆盖连续区间（ASCII 段）
      2) SPARSE_TINY：range_start + unicode_list（相对偏移）
    """
    covered = set()

    m = re.search(r"\.range_start = (\d+), \.range_length = (\d+)", body)
    if m:
        start, length = int(m.group(1)), int(m.group(2))
        # 只有非 sparse 的那一段直接就是连续区间；sparse 段的 range_length 是
        # 首尾跨度，不能当成全覆盖，下面用 unicode_list 精确补。
        if ".unicode_list = NULL" in body:
            covered |= set(range(start, start + length))

    # sparse 段：range_start 是基准，unicode_list 是相对偏移
    for name in re.findall(r"\.unicode_list = (unicode_list_\d+)", body):
        offs = parse_unicode_list(body, name)
        if not offs:
            continue
        # 找到与这个 unicode_list 同段的 range_start
        seg = re.search(
            r"\.range_start = (\d+),\s*\.range_length = \d+,\s*"
            r"\.glyph_id_start = \d+,\s*\.unicode_list = %s" % re.escape(name),
            body)
        if not seg:
            continue
        base = int(seg.group(1))
        covered |= set(base + off for off in offs)

    return covered


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--size", type=int, default=None, help="只校验某个字号")
    args = ap.parse_args()

    want_chars = collect_chars() | set(c for c in CJK_CHARS_FALLBACK if _is_cjk(c))
    want = set(ord(c) for c in want_chars)
    print("源码字符集: %d 个中文字" % len(want))

    sizes = [args.size] if args.size else [16, 20, 24]
    failed = False
    for size in sizes:
        path = os.path.join(FONT_DIR, "ui_font_CJK_%d.c" % size)
        if not os.path.isfile(path):
            print("[%dpx] 缺失: %s" % (size, path))
            failed = True
            continue
        with open(path, "r", encoding="utf-8", errors="ignore") as fh:
            body = fh.read()
        covered = glyph_codepoints(body)
        kbytes = os.path.getsize(path) / 1024.0

        missing = sorted(want - covered)
        # ASCII 可打印段也必须齐全，否则数字/单位会变成方块。
        # 到 0x7E 为止：0x7F 是 DEL，不可打印，lv_font_conv 也不会为它出字形。
        missing_ascii = sorted(set(range(0x20, 0x7F)) - covered)

        status = "OK" if not missing and not missing_ascii else "缺字"
        print("[%dpx] %.1f KB  覆盖 %d 个码位  %s"
              % (size, kbytes, len(covered), status))
        if missing:
            failed = True
            print("       缺 %d 个汉字: %s"
                  % (len(missing), "".join(chr(c) for c in missing)))
        if missing_ascii:
            failed = True
            print("       缺 %d 个 ASCII: %s"
                  % (len(missing_ascii), "".join(chr(c) for c in missing_ascii)))

    if failed:
        print("\n校验未通过：设备上会出现豆腐块。")
        return 1
    print("\n校验通过：所有源码用到的字都有字形。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
