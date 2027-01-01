#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the FreeLoader selection, excluding its countdown and clock.

Run with private, 1280x720 BGRA framebuffer captures immediately before
Down, after Down, and after Up. The first entry (ACPI PIC) must already
be selected. Compare the whole selection rows, not the countdown.
The raw frames stay local; this script contains no OS files.
"""
import argparse
from pathlib import Path

WIDTH, HEIGHT, PITCH = 1280, 720, 5120
# Menu with the two existing ACPI PIC/APIC entries, centered in 1280x720.
# Exclude the timeout immediately below the second row.
LEFT, TOP, RIGHT, BOTTOM = 500, 368, 781, 400


def selection(path):
    data = path.read_bytes()
    if len(data) != PITCH * HEIGHT:
        raise ValueError(f"{path}: expected {PITCH * HEIGHT} bytes")
    return b"".join(data[y * PITCH + LEFT * 4:y * PITCH + RIGHT * 4]
                    for y in range(TOP, BOTTOM))


def menu_rows(path):
    data = path.read_bytes()
    if len(data) != PITCH * HEIGHT:
        raise ValueError("incorrect framebuffer size")
    def pixel(x, y):
        off = y * PITCH + x * 4
        return data[off:off + 3]
    if pixel(100, 10) != bytes.fromhex("00007f"):
        raise ValueError("FreeLoader header not visible")
    return pixel(500, 370), pixel(500, 388)


def check(before, down, up):
    gray, blue = bytes.fromhex("7f7f7f"), bytes.fromhex("7f0000")
    if menu_rows(before) != (gray, blue):
        raise ValueError("FreeLoader ACPI PIC selection not visible")
    if menu_rows(down) != (blue, gray):
        raise ValueError("Down did not select the APIC entry")
    if menu_rows(up) != (gray, blue) or selection(before) != selection(up):
        raise ValueError("Up did not restore the PIC selection")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("down", type=Path)
    parser.add_argument("up", type=Path)
    args = parser.parse_args()
    try:
        check(args.before, args.down, args.up)
    except ValueError as exc:
        parser.exit(1, f"FAIL: {exc}\n")
    print("PASS: Down changed and Up restored the selected row")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
