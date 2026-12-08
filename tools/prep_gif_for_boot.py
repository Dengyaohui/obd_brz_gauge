#!/usr/bin/env python3
"""
prep_gif_for_boot.py — 把白底/浅底 GIF 处理成适合仪表开机动画的版本。

为什么需要
==========
仪表的界面是纯黑底，开机动画播放区也是黑底（播放格式 delta_varint_rgb565_black）。
如果素材是白底，开机时圆屏会先闪一大块白光，再切到黑底 UI，观感很割裂。
所以要把背景变黑，同时**不能**把车身内部的白色高光也变黑。

做法
====
从画面四个角做 flood fill（连通区域填充），只把"和边缘连通的浅色区域"涂黑。
车身内部孤立的白色像素（格纹、车号、反光）因为不与边缘连通，会被保留。

用法
====
    python tools/prep_gif_for_boot.py 输入.gif 输出.gif
    python tools/prep_gif_for_boot.py 输入.gif 输出.gif --thresh 40
    python tools/prep_gif_for_boot.py 输入.gif 输出.gif --size 360     # 同时缩放
"""

import argparse
import sys
from pathlib import Path

try:
    from PIL import Image, ImageDraw
except ImportError:
    print("ERROR: 需要 Pillow。  pip install Pillow", file=sys.stderr)
    sys.exit(1)


def corner_color(im: Image.Image):
    """取四角中最常见的颜色作为背景色推定值。"""
    w, h = im.size
    px = im.convert("RGB").load()
    corners = [px[0, 0], px[w - 1, 0], px[0, h - 1], px[w - 1, h - 1]]
    counts = {}
    for c in corners:
        counts[c] = counts.get(c, 0) + 1
    return max(counts, key=counts.get)


def is_light(rgb) -> bool:
    r, g, b = rgb
    return (r + g + b) / 3.0 > 200


def process_frame(im: Image.Image, thresh: int, force_black_bg: bool) -> Image.Image:
    rgb = im.convert("RGB")
    d = ImageDraw.Draw(rgb)
    w, h = rgb.size
    black = (0, 0, 0)
    if force_black_bg or is_light(corner_color(rgb)):
        # 四角都做一次，覆盖"背景与边缘连通"的各种情况
        for seed in ((0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)):
            try:
                ImageDraw.floodfill(rgb, seed, black, thresh=thresh)
            except Exception:
                pass
    return rgb


def main() -> int:
    ap = argparse.ArgumentParser(description="把浅底 GIF 的背景转成黑色")
    ap.add_argument("src")
    ap.add_argument("dst")
    ap.add_argument("--thresh", type=int, default=40,
                    help="flood fill 颜色容差（0-255，默认 40；抗锯齿边缘大就调大）")
    ap.add_argument("--size", type=int, default=0,
                    help="输出边长（正方形），0 表示保持原尺寸")
    ap.add_argument("--force", action="store_true",
                    help="即使四角不是浅色也强制背景转黑")
    ap.add_argument("--dump-first", default="",
                    help="把处理后的第一帧另存为 PNG，便于肉眼检查")
    args = ap.parse_args()

    src = Path(args.src)
    if not src.is_file():
        print(f"ERROR: 找不到 {src}", file=sys.stderr)
        return 1

    im = Image.open(src)
    n = getattr(im, "n_frames", 1)
    frames, durations = [], []

    for i in range(n):
        im.seek(i)
        f = process_frame(im, args.thresh, args.force)
        if args.size > 0:
            # 保持比例缩放，居中放到正方形黑底上（避免拉伸变形）
            w, h = f.size
            scale = min(args.size / w, args.size / h)
            nw, nh = max(1, round(w * scale)), max(1, round(h * scale))
            canvas = Image.new("RGB", (args.size, args.size), (0, 0, 0))
            canvas.paste(f.resize((nw, nh), Image.LANCZOS), ((args.size - nw) // 2, (args.size - nh) // 2))
            f = canvas
        frames.append(f)
        durations.append(im.info.get("duration", 100))

    dst = Path(args.dst)
    dst.parent.mkdir(parents=True, exist_ok=True)
    frames[0].save(dst, save_all=True, append_images=frames[1:],
                   duration=durations, loop=0, optimize=False)

    print(f"prep_gif: {dst}")
    print(f"  frames    : {len(frames)}")
    print(f"  total     : {sum(durations)} ms")
    print(f"  size      : {frames[0].size[0]}x{frames[0].size[1]}")
    print(f"  threshold : {args.thresh}")

    if args.dump_first:
        frames[0].save(args.dump_first)
        print(f"  first frame dumped: {args.dump_first}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
