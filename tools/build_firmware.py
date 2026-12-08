#!/usr/bin/env python3
"""Build CamperUI firmware binaries for Waveshare 4" (480x480) and/or 7" (800x480)."""

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ARDUINO_CLI = Path(
    os.environ.get(
        "ARDUINO_CLI",
        r"C:\Users\njest\AppData\Local\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe",
    )
)
BOOT_APP0 = Path(
    r"C:\Users\njest\AppData\Local\Arduino15\packages\esp32\hardware\esp32\3.3.11\tools\partitions\boot_app0.bin"
)
FQBN = (
    "esp32:esp32:esp32s3:"
    "CPUFreq=240,CDCOnBoot=cdc,PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB"
)

TARGETS = {
    "4inch": "BOARD_WAVESHARE_4",
    "7inch": "BOARD_WAVESHARE_7",
}


def merge_compact_bin(out_dir: Path, target: str) -> Path:
    bootloader = out_dir / "CamperUI.ino.bootloader.bin"
    partitions = out_dir / "CamperUI.ino.partitions.bin"
    app = out_dir / "CamperUI.ino.bin"
    merged = out_dir / f"CamperUI-{target}-merged.bin"

    parts = [
        (0x0000, bootloader),
        (0x8000, partitions),
        (0xE000, BOOT_APP0),
        (0x10000, app),
    ]
    for _, path in parts:
        if not path.is_file():
            raise FileNotFoundError(f"Missing binary part: {path}")

    end_addr = max(offset + path.stat().st_size for offset, path in parts)
    buf = bytearray(b"\xff" * end_addr)
    for offset, path in parts:
        data = path.read_bytes()
        buf[offset : offset + len(data)] = data

    merged.write_bytes(buf)
    ota_bin = out_dir / f"CamperUI-{target}.bin"
    shutil.copy2(app, ota_bin)
    print(f"[{target}] OTA binary:    {ota_bin} ({ota_bin.stat().st_size:,} bytes)")
    print(f"[{target}] Merged binary: {merged} ({merged.stat().st_size:,} bytes)")
    return merged


def build_target(target: str) -> None:
    flag = TARGETS[target]
    out_dir = ROOT / "build" / target
    cache_dir = ROOT / "build" / f".cache-{target}"
    out_dir.mkdir(parents=True, exist_ok=True)
    cache_dir.mkdir(parents=True, exist_ok=True)

    cmd = [
        str(ARDUINO_CLI),
        "compile",
        "--fqbn",
        FQBN,
        "--output-dir",
        str(out_dir),
        "--build-path",
        str(cache_dir),
        "--build-property",
        f"compiler.cpp.extra_flags=-D{flag}",
        "--build-property",
        f"compiler.c.extra_flags=-D{flag}",
        str(ROOT / "CamperUI.ino"),
    ]
    print(f"\n=== Building target '{target}' (-D{flag}) ===")
    res = subprocess.run(cmd, cwd=str(ROOT))
    if res.returncode != 0:
        sys.exit(res.returncode)

    merge_compact_bin(out_dir, target)


def main() -> None:
    parser = argparse.ArgumentParser(description="Build CamperUI firmware targets.")
    parser.add_argument(
        "target",
        nargs="?",
        default="all",
        choices=["4inch", "7inch", "all"],
        help="Target board to build (default: all)",
    )
    args = parser.parse_args()
    targets = ["4inch", "7inch"] if args.target == "all" else [args.target]
    for t in targets:
        build_target(t)


if __name__ == "__main__":
    main()
