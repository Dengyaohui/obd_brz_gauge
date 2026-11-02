# -*- coding: utf-8 -*-
"""渲染中文字体候选对比图（仅开发期用，不参与固件构建）。

为什么需要它：设备上中文好不好看只能靠肉眼，而烧一次固件要等好几分钟。
用 PIL 在同样的字号/配色下先渲染一遍，就能在烧录前挑出最合适的中文字体。

输出：tools/_fonttest/preview.png
"""
import os
from PIL import Image, ImageDraw, ImageFont

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "_fonttest")
os.makedirs(OUT_DIR, exist_ok=True)

# (标签, 字体路径, ttc 索引)
CANDIDATES = [
    ("simhei.ttf   黑体",     r"C:\Windows\Fonts\simhei.ttf", 0),
    ("Deng.ttf     等线",     r"C:\Windows\Fonts\Deng.ttf", 0),
    ("Dengb.ttf    等线粗",   r"C:\Windows\Fonts\Dengb.ttf", 0),
    ("NotoSansSC   思源黑",   r"C:\Windows\Fonts\NotoSansSC-VF.ttf", 0),
    ("msyh.ttc     雅黑",     r"C:\Windows\Fonts\msyh.ttc", 0),
    ("msyhbd.ttc   雅黑粗",   r"C:\Windows\Fonts\msyhbd.ttc", 0),
]

# 设备上真正出现的文案（含最长的数据项名和标题）
SAMPLE_CN = "水温 进气温度 机油温度 油门踏板 转速 设置 语言 上下滑动返回"
SAMPLE_MIX = "WiFi 已就绪, 请连接手机   最大 = 关"
SAMPLE_ASCII = "CLT 100% RACECHRONO OBD2 Generic"

SIZES = [16, 20, 24]
SCALE = 3            # 放大倍数，便于看清笔画
PAD = 6
BG = (0, 0, 0)
FG = (255, 255, 255)


def render_row(label, font_path, ttc_index=0):
    """渲染一个字体在 16/20/24 三个字号下的中文 + 中英混排 + 纯英文。"""
    blocks = []
    for size in SIZES:
        try:
            f = ImageFont.truetype(font_path, size, index=ttc_index)
        except Exception as exc:                      # noqa: BLE001
            return None, "无法加载: %s" % exc
        # 逐段量宽，拼成一行
        texts = [SAMPLE_CN, SAMPLE_MIX, SAMPLE_ASCII]
        tmp = Image.new("RGB", (1, 1))
        d = ImageDraw.Draw(tmp)
        widths = [d.textlength(t, font=f) for t in texts]
        gap = 24
        w = int(sum(widths) + gap * (len(texts) - 1)) + PAD * 2
        h = int(size * 1.8) + PAD * 2
        img = Image.new("RGB", (w, h), BG)
        d = ImageDraw.Draw(img)
        x = PAD
        for t, tw in zip(texts, widths):
            d.text((x, PAD), t, font=f, fill=FG)
            x += tw + gap
        blocks.append(img)

    total_w = max(b.width for b in blocks)
    total_h = sum(b.height for b in blocks) + 26
    canvas = Image.new("RGB", (total_w, total_h), (16, 16, 16))
    d = ImageDraw.Draw(canvas)
    try:
        lab_font = ImageFont.truetype(r"C:\Windows\Fonts\consola.ttf", 18)
    except Exception:                                 # noqa: BLE001
        lab_font = ImageFont.load_default()
    d.text((PAD, 4), "%s   (16 / 20 / 24 px)" % label, font=lab_font, fill=(120, 220, 120))
    y = 26
    for b in blocks:
        canvas.paste(b, (0, y))
        y += b.height
    return canvas, None


def main():
    rows = []
    for label, path, idx in CANDIDATES:
        if not os.path.isfile(path):
            print("跳过（文件不存在）: %s" % path)
            continue
        img, err = render_row(label, path, idx)
        if img is None:
            print("跳过 %s : %s" % (label, err))
            continue
        rows.append(img)
        print("已渲染 %s  %dx%d" % (label, img.width, img.height))

    if not rows:
        print("没有可渲染的字体")
        return 1

    total_w = max(r.width for r in rows)
    total_h = sum(r.height + 8 for r in rows)
    out = Image.new("RGB", (total_w, total_h), (16, 16, 16))
    y = 0
    for r in rows:
        out.paste(r, (0, y))
        y += r.height + 8
    out = out.resize((out.width * SCALE // 2, out.height * SCALE // 2), Image.NEAREST)

    dst = os.path.join(OUT_DIR, "preview.png")
    out.save(dst)
    print("\n已保存: %s  (%dx%d)" % (dst, out.width, out.height))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
