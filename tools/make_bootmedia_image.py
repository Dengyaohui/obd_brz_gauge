#!/usr/bin/env python3
"""
make_bootmedia_image.py — 把 bootmedia/slot_a 打包成**裸分区镜像** bootmedia.bin。

为什么不用 SPIFFS
=================
设备固件（main/app_obd_dsp/boot_media_mount.c）是**按固定偏移裸读**这个分区的：

    BOOTMEDIA_MANIFEST_OFFSET = 0x0000   // boot_block.txt 的内容（纯文本）
    BOOTMEDIA_BIN_OFFSET      = 0x1000   // boot_block.bin 的内容（压缩动画）

而 `spiffs_create_partition_image()` 生成的是 **SPIFFS 文件系统镜像**：偏移 0 是
SPIFFS 的对象索引表（实测开头为 01 80 01 00 ...），不是 manifest 文本。
于是 `manifest_present()` 读到首字节 0x01（要求 'a'..'z'）→ 返回 false →
播放器认为"没有动画"，**静默跳过播放**（不报错、不卡死，只是没有开机动画）。

所以本脚本直接按运行时约定拼裸镜像。

布局
====
    0x0000                  boot_block.txt 原文（最多 4 KB，右侧不填充）
    0x1000                  boot_block.bin 原文
    剩余                    0xFF 填充到分区大小

用法
====
    python tools/make_bootmedia_image.py \
        --src bootmedia/slot_a \
        --out build/bootmedia.bin

可选：--size 0x5E0000（默认与 partitions.csv 中 bootmedia 分区一致）
      --no-fill        只生成到有效数据末尾（烧录更快，但旧数据残留不清理）
"""

import argparse
import sys
from pathlib import Path

MANIFEST_OFFSET = 0x0000
MANIFEST_MAX = 0x1000
BIN_OFFSET = 0x1000
DEFAULT_PARTITION_SIZE = 0x5E0000   # partitions.csv: bootmedia, data, 0x82, 0xA20000, 0x5E0000


def die(msg: str) -> None:
    print(f"make_bootmedia: ERROR: {msg}", file=sys.stderr)
    sys.exit(1)


def main() -> int:
    ap = argparse.ArgumentParser(description="Pack bootmedia/slot_a into a raw partition image")
    ap.add_argument("--src", required=True, help="slot_a directory (boot_block.txt + boot_block.bin)")
    ap.add_argument("--out", required=True, help="output image path")
    ap.add_argument("--size", type=lambda s: int(s, 0), default=DEFAULT_PARTITION_SIZE,
                    help=f"partition size in bytes (default {DEFAULT_PARTITION_SIZE:#x})")
    ap.add_argument("--no-fill", action="store_true",
                    help="do not pad with 0xFF up to --size (only write valid data)")
    args = ap.parse_args()

    src = Path(args.src)
    manifest_path = src / "boot_block.txt"
    data_path = src / "boot_block.bin"

    if not manifest_path.is_file():
        die(f"missing {manifest_path}")
    if not data_path.is_file():
        die(f"missing {data_path}")

    manifest = manifest_path.read_bytes()
    data = data_path.read_bytes()

    if not manifest:
        die(f"{manifest_path} is empty")
    if len(manifest) > MANIFEST_MAX:
        die(f"{manifest_path} is {len(manifest)} bytes, exceeds manifest slot ({MANIFEST_MAX} bytes)")

    # 与设备端 manifest_present() 的判据保持一致：首字节必须是小写字母。
    if not (ord('a') <= manifest[0] <= ord('z')):
        die(f"{manifest_path} must start with a lowercase letter (device probe checks this), "
            f"got 0x{manifest[0]:02X}")

    need = BIN_OFFSET + len(data)
    if need > args.size:
        die(f"payload needs {need:,} bytes but partition is only {args.size:,} bytes")

    if args.no_fill:
        total = (need + 0xFFF) & ~0xFFF       # 4 KB 对齐
    else:
        total = args.size

    img = bytearray(b"\xFF" * total)
    img[MANIFEST_OFFSET:MANIFEST_OFFSET + len(manifest)] = manifest
    img[BIN_OFFSET:BIN_OFFSET + len(data)] = data

    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(img)

    print(f"make_bootmedia: {out}")
    print(f"  manifest : {len(manifest):,} bytes @ 0x{MANIFEST_OFFSET:04X}")
    print(f"  anim bin : {len(data):,} bytes @ 0x{BIN_OFFSET:04X}")
    print(f"  image    : {total:,} bytes ({'filled to partition size' if not args.no_fill else 'trimmed to 4 KB alignment'})")

    # 自检：确认偏移 0 处确实是 manifest 原文（这一步能直接防住当初的 SPIFFS 混用问题）
    if img[0:len(manifest)] != manifest:
        die("self-check failed: manifest not at offset 0")
    print("  self-check: manifest prefix at offset 0 OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
