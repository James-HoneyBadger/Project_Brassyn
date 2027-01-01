#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Synthetic IA-32 Apple boot argument and QMP test helpers."""

import argparse
import json
import os
from pathlib import Path
import socket
import struct
import subprocess
import tempfile
import time

HERE = Path(__file__).resolve().parent
FB = 0x10000000


def firmware(work, macho, width, height, owned=True, resident=False, *, atv=False):
    if (not 4096 <= len(macho) < (20 if resident else 1) * 1024 * 1024 or len(macho) % 4096 or
            macho[:4] != b"\xce\xfa\xed\xfe"):
        raise ValueError("expected small page-aligned static Mach-O")
    end = 0x100000 + len(macho)
    ranges = [(0, 0, 0x100000), (2 if owned else 7, 0x100000, end), (7, end, 0x0C000000),
              (0, 0x0C000000, 0x10000000)]
    if os.environ.get("HBBOOT_EFI_HOLE") == "1":
        assert end < 0x025B0000
        ranges[2:3] = [(7,end,0x025B0000),(0,0x025B0000,0x02601000),
                       (7,0x02601000,0x0C000000)]
    if atv:
        # Synthetic Apple TV 1 layout; no captured firmware or ACPI data.
        if not resident or not owned or end >= 0x025B0000:
            raise ValueError("Apple TV layout requires an owned resident loader")
        ranges = ranges[:2] + [
            (7, end, 0x025B0000), (0, 0x025B0000, 0x02601000),
            (7, 0x02601000, 0x0F000000), (0, 0x0F000000, 0x0F004000),
            (7, 0x0F004000, 0x0F171000), (10, 0x0F171000, 0x0F372000),
            (7, 0x0F372000, 0x0FEBD000), (0, 0x0FEBD000, 0x10000000)]
    elif resident:
        # Apple EFI overlays outside the loaded executable, including a
        # firmware runtime region inside a larger conventional descriptor.
        ranges.append((6, end+0x10000, end+0x40000))
        ranges.append((5, 0x09000000, 0x09100000))
    efi_map = b"".join(struct.pack("<IIQQQQQ", typ, 0, lo, 0,
                                  (hi - lo) // 4096, (1<<63) if typ in (5,6) else 0, 0)
                       for typ, lo, hi in ranges)
    args = bytearray(1128)
    struct.pack_into("<HH", args, 0, 4, 1)
    struct.pack_into("<4I", args, 1028, 0x0F002000, len(efi_map), 48, 1)
    struct.pack_into("<6I", args, 1044, 0x10028000 if atv else FB, 2,
                     (width if atv else width + 32) * 4,
                     width, height, 32)
    struct.pack_into("<2I", args, 1076, 0x100000, len(macho))
    args[1096] = 32
    # Minimal synthetic EFI32 system table. No runtime services are provided. The smoke shim populates a QEMU-only
    # ACPI configuration entry if it finds a valid BIOS RSDP.
    import zlib
    system=bytearray(4096)
    struct.pack_into("<QIIII",system,0,0x5453595320494249,0x1000a,72,0,0)
    struct.pack_into("<II",system,64,1,0x0F003080)
    struct.pack_into("<I",system,16,zlib.crc32(system[:72]))
    struct.pack_into("<I",args,1092,0x0F003000)
    (work/"system.bin").write_bytes(system)
    for name, data in (("args.bin", args), ("map.bin", efi_map), ("macho.bin", macho)):
        (work / name).write_bytes(data)
    subprocess.run(["gcc", "-m32", "-c", str(HERE / "smoke.S"), "-o", "smoke.o"],
                   cwd=work, check=True)
    subprocess.run(["ld", "-m", "elf_i386", "--build-id=none", "-T",
                    str(HERE / "smoke.ld"), "-o", "smoke.elf", "smoke.o"],
                   cwd=work, check=True)


def command(stream, name, args=None):
    request = {"execute": name}
    if args:
        request["arguments"] = args
    stream.write((json.dumps(request) + "\n").encode())
    while True:
        line = stream.readline()
        if not line:
            raise RuntimeError("QMP disconnected")
        reply = json.loads(line)
        if "error" in reply:
            raise RuntimeError(reply["error"])
        if "return" in reply:
            return reply["return"]

