#!/usr/bin/env python3
"""Install the VM-only MBR stub, preserving Windows disk signature and partitions.
Run only on a stopped, disposable INSTALL.img after text-mode setup.
"""
import os, struct, sys
from pathlib import Path
img, stub = map(Path,sys.argv[1:])
assert img.name.endswith("-INSTALL.img") and img.is_file() and not img.is_symlink()
assert img.stat().st_size==16106127360
body=stub.read_bytes()
assert len(body)==440
backup=img.with_suffix(".mbr-before.bin")
with img.open("r+b") as f:
    old=f.read(512)
    assert len(old)==512 and old[510:]==b"\x55\xaa"
    assert not any(old[:440]), "Refusing to replace nonblank existing MBR bootstrap"
    assert old[446]==0x80 and old[450]==0x07
    assert struct.unpack_from("<II",old,454)==(2048,31324160)
    assert old[462]==0 and old[466]==0x0c
    assert struct.unpack_from("<II",old,470)==(31326208,131072)
    assert not any(old[478:510])
    f.seek(2048*512)
    vbr=f.read(512)
    assert vbr[3:11]==b"NTFS    " and vbr[510:]==b"\x55\xaa"
    with backup.open("xb") as saved:
        saved.write(old); saved.flush(); os.fsync(saved.fileno())
    f.seek(0);f.write(body);f.flush();os.fsync(f.fileno())
    f.seek(0);assert f.read(512)==body+old[440:]
print("PASS: VM bootstrap installed; disk signature, partition table and MBR signature unchanged")
