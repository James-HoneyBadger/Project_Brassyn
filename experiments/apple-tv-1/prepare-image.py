#!/usr/bin/env python3
"""Prepare a fresh, file-backed NTATV v1.1 test disk for Windows 2000 setup.

No block-device writes. This intentionally DOES NOT install Windows or claim native boot.
Requires Python 3, 7z, mtools. Obtain Windows media privately from your licensed copy.
"""
import argparse
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile

NTATV_SHA256 = "bfabc3b50b048594aa3ea0f927352767d7a5c51ed2d35da1fd2374eac82719ed"
SECTOR = 512
ALIGN = 2048  # 1 MiB
DISK_SECTORS = 15 * (1024**3) // SECTOR
BOOT_SECTORS = 64 * (1024**2) // SECTOR
BOOT_START = DISK_SECTORS - BOOT_SECTORS
OS_START = ALIGN
OS_SECTORS = BOOT_START - OS_START
REQUIRED = ("boot.efi", "freeldr.sys", "com.apple.Boot.plist",
            "System/Library/Extensions/Dummy.kext/Contents/Info.plist",
            "System/Library/Extensions/Dummy.kext/Contents/MacOS/DummyKext")


def sha(path):
    h = hashlib.sha256()
    with path.open("rb") as inp:
        for chunk in iter(lambda: inp.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def run(*cmd):
    subprocess.run(cmd, check=True)


def chs(lba):
    cylinder, remainder = divmod(lba, 255 * 63)
    if cylinder > 1023:
        return b"\xfe\xff\xff"
    head, sector = divmod(remainder, 63)
    return bytes((head, (sector + 1) | ((cylinder >> 2) & 0xc0),
                  cylinder & 0xff))


def mbr_entry(status, kind, start, count):
    return struct.pack("<B3sB3sII", status, chs(start),
                       kind, chs(start + count - 1), start, count)


def prepare(iso, output):
    if not iso.is_file() or iso.is_symlink():
        raise ValueError("NTATV ISO must be a regular local file")
    if sha(iso) != NTATV_SHA256:
        raise ValueError("NTATV ISO checksum mismatch")
    if output.suffix != ".img" or output.exists() or output.is_symlink():
        raise ValueError("Choose a NEW .img regular-file path; never a drive")
    if not output.parent.is_dir():
        raise ValueError("Output parent directory must already exist")
    # No existing file, link or block device can be overwritten.
    with tempfile.TemporaryDirectory(prefix=".ntatv-", dir=output.parent) as tmp:
        t = Path(tmp)
        run("7z", "x", "-y", "-o" + str(t / "iso"), str(iso), "Boot/*")
        boot = t / "iso" / "Boot"
        for name in REQUIRED:
            if not (boot / name).is_file():
                raise ValueError("Missing upstream boot file: " + name)
        fat = t / "boot.fat"
        with fat.open("xb") as fp:
            fp.truncate(BOOT_SECTORS * SECTOR)
        run("mformat", "-i", str(fat), "-F", "-H", str(BOOT_START),
            "-v", "BOOT", "::")
        with fat.open("rb") as bp:
            primary = bp.read(SECTOR)
            if (struct.unpack_from("<H", primary, 11)[0] != SECTOR
                    or struct.unpack_from("<I", primary, 28)[0] != BOOT_START
                    or struct.unpack_from("<I", primary, 32)[0] != BOOT_SECTORS
                    or primary[82:90] != b"FAT32   "
                    or primary[510:512] != b"\x55\xaa"):
                raise ValueError("FAT32 BPB disagrees with MBR")
            backup_lba = struct.unpack_from("<H", primary, 50)[0]
            bp.seek(backup_lba * SECTOR)
            if bp.read(SECTOR) != primary:
                raise ValueError("FAT32 backup boot sector mismatch")
        files = []
        # Explicitly omit macOS Finder metadata, not actual EFI boot assets.
        for p in sorted(boot.rglob("*")):
            if p.is_symlink():
                raise ValueError("Unexpected symlink in upstream boot tree")
            rel = p.relative_to(boot).as_posix()
            if p.name == ".DS_Store":
                continue
            if p.is_dir():
                run("mmd", "-i", str(fat), "::/" + rel)
            elif p.is_file():
                run("mcopy", "-i", str(fat), str(p), "::/" + rel)
                files.append((p, rel))
        for index, (p, rel) in enumerate(files):
            copy = t / f"verify-{index}"
            run("mcopy", "-i", str(fat), "::/" + rel, str(copy))
            if sha(copy) != sha(p):
                raise ValueError("FAT verification mismatch: " + rel)
        mbr = bytearray(SECTOR)
        mbr[446:462] = mbr_entry(0x80, 0x07, OS_START, OS_SECTORS)
        mbr[462:478] = mbr_entry(0, 0x0C, BOOT_START, BOOT_SECTORS)
        mbr[510:512] = b"\x55\xaa"
        # Staged, not installed: Setup must format partition 1 and install its MBR.
        with output.open("xb") as dst:
            dst.truncate(DISK_SECTORS * SECTOR)
            dst.seek(0)
            dst.write(mbr)
            dst.seek(BOOT_START * SECTOR)
            with fat.open("rb") as src:
                for chunk in iter(lambda: src.read(1024 * 1024), b""):
                    dst.write(chunk)
            dst.flush()
            os.fsync(dst.fileno())
        with output.open("rb") as fp:
            if fp.read(SECTOR) != mbr:
                raise ValueError("MBR readback mismatch")
            fp.seek(BOOT_START * SECTOR)
            h = hashlib.sha256()
            remaining = BOOT_SECTORS * SECTOR
            while remaining:
                block = fp.read(min(1024 * 1024, remaining))
                if not block:
                    raise ValueError("Short image")
                h.update(block)
                remaining -= len(block)
            if h.hexdigest() != sha(fat):
                raise ValueError("EFI boot partition readback mismatch")
        # mtools can inspect the FAT filesystem at its exact offset in the raw image.
        run("mdir", "-i", f"{output}@@{BOOT_START * SECTOR}", "::/")
    print("STAGED_ONLY: Windows partition is empty; OS is NOT installed.")
    print(f"image={output} size={DISK_SECTORS * SECTOR} bytes")
    print(f"partition 1: active NTFS-type, start={OS_START}, sectors={OS_SECTORS}")
    print(f"partition 2: FAT32 BOOT, start={BOOT_START}, sectors={BOOT_SECTORS}")
    print("PASS: pinned ISO, boot payload file checksums, MBR, FAT32 readback")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ntatv_iso", type=Path)
    parser.add_argument("output_img", type=Path)
    args = parser.parse_args()
    prepare(args.ntatv_iso.absolute(), args.output_img.absolute())
