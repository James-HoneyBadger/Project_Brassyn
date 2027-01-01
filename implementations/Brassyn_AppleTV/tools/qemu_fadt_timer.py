#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Derive a private QEMU-only FADT with the PIIX4 PM timer address.

Never use the derived table on hardware. Input and output are regular files;
the source is immutable and an existing destination is never overwritten.
"""
import argparse
import struct
from pathlib import Path

APPLE_PM_TIMER = 0x408
QEMU_PIIX4_PM_TIMER = 0x608


def derive_fadt(data: bytes) -> bytes:
    """Change only the two timer address fields and the ACPI checksum."""
    if len(data) < 220 or data[:4] != b"FACP":
        raise ValueError("expected an extended FADT")
    length = struct.unpack_from("<I", data, 4)[0]
    if length != len(data) or sum(data) % 256:
        raise ValueError("FADT length or checksum mismatch")
    if struct.unpack_from("<I", data, 76)[0] != APPLE_PM_TIMER:
        raise ValueError("unexpected legacy PM timer port")
    if data[208:211] != bytes((1, 32, 0)):
        raise ValueError("expected a 32-bit system-I/O timer GAS")
    if struct.unpack_from("<Q", data, 212)[0] != APPLE_PM_TIMER:
        raise ValueError("unexpected extended PM timer port")
    result = bytearray(data)
    struct.pack_into("<I", result, 76, QEMU_PIIX4_PM_TIMER)
    struct.pack_into("<Q", result, 212, QEMU_PIIX4_PM_TIMER)
    result[9] = 0
    result[9] = (-sum(result)) & 255
    return bytes(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    if not args.source.is_file() or args.source.stat().st_size > 4096:
        parser.error("source must be an ordinary FADT file of at most 4 KiB")
    try:
        result = derive_fadt(args.source.read_bytes())
        with args.destination.open("xb") as out:
            out.write(result)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print("QEMU-only FADT: PM timer 0x408 -> 0x608; checksum valid")


if __name__ == "__main__":
    main()
