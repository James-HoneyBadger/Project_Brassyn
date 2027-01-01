#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline NTATV MBR-to-GPT layout trial. No physical devices or boot claims."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import uuid
import install_image as base
import multiboot_stage as multi

BASIC_DATA = uuid.UUID("ebd0a0a2-b9e5-4433-87c0-68b6b72699c7")
WIN_SECTORS = 31324160
FAT_SECTORS = 131072
SRC_WIN = 2048
SRC_FAT = 31326208

def source_geometry(path):
    path = base.regular(path)
    if path.stat().st_size != (SRC_FAT+FAT_SECTORS)*512:
        raise ValueError("unexpected NTATV source image size")
    with path.open("rb") as f:
        mbr = base.read_at(f,0,512)
        if mbr[510:] != b"\x55\xaa":
            raise ValueError("missing MBR")
        rows=[(mbr[i],mbr[i+4],*struct.unpack_from("<II",mbr,i+8))
              for i in range(446,510,16)]
        if rows != [(0x80,7,SRC_WIN,WIN_SECTORS),(0,12,SRC_FAT,FAT_SECTORS),
                    (0,0,0,0),(0,0,0,0)]:
            raise ValueError("unexpected NTATV MBR layout")
        win=base.read_at(f,SRC_WIN,512)
        fat=base.read_at(f,SRC_FAT,512)
        if (win[3:11]!=b"NTFS    " or win[510:]!=b"\x55\xaa" or
            struct.unpack_from("<H",win,11)[0]!=512 or
            struct.unpack_from("<I",win,28)[0]!=SRC_WIN or
            struct.unpack_from("<Q",win,40)[0]!=WIN_SECTORS-1 or
            base.read_at(f,SRC_WIN+WIN_SECTORS-1,512)!=win):
            raise ValueError("NTFS boot sector/backup geometry mismatch")
        backup=struct.unpack_from("<H",fat,50)[0]
        if (fat[82:90]!=b"FAT32   " or fat[510:]!=b"\x55\xaa" or
            struct.unpack_from("<H",fat,11)[0]!=512 or
            struct.unpack_from("<I",fat,28)[0]!=SRC_FAT or
            struct.unpack_from("<I",fat,32)[0]!=FAT_SECTORS or
            not 0<backup<struct.unpack_from("<H",fat,14)[0] or
            base.read_at(f,SRC_FAT+backup,512)!=fat):
            raise ValueError("FAT32 geometry mismatch")
    return win,fat,backup,mbr[440:444]

def layout(entries):
    reserved=entries[-1]
    if reserved["type"]!=str(base.RESERVED):raise ValueError("no reserved span")
    first=reserved["start"]
    if first%base.ALIGN:raise ValueError("unaligned reserved start")
    def part(name,start,count):
        if start+count-1 > reserved["end"]:raise ValueError("insufficient room")
        return dict(type=str(BASIC_DATA),id=str(uuid.uuid4()),start=start,
                    end=start+count-1,flags=0,name=name)
    wind=part("HB Brassyn NTFS",first,WIN_SECTORS)
    fat=part("NTATV Boot FAT32",wind["end"]+1,FAT_SECTORS)
    rest=dict(reserved,start=fat["end"]+1)
    if rest["start"]>rest["end"]:raise ValueError("no remaining free span")
    return entries[:-1]+[wind,fat,rest]

def relocated_boot(raw,new_start):
    if not 34<=new_start<=0xffffffff:raise ValueError("invalid hidden sector")
    out=bytearray(raw);struct.pack_into("<I",out,28,new_start)
    return bytes(out)

def stage_fat(source,output,new_start):
    """Make a relocated FAT file only. Primary and backup BPB are patched."""
    _,fat,backup,_=source_geometry(source)
    if output.suffix!=".img" or output.exists() or output.is_symlink():
        raise ValueError("new regular image required")
    with source.open("rb") as src, output.open("xb") as dst:
        dst.write(base.read_at(src,SRC_FAT,FAT_SECTORS*512))
        patched=relocated_boot(fat,new_start)
        for lba in (0,backup):
            dst.seek(lba*512);dst.write(patched)
    with output.open("rb") as f:
        data=f.read()
    with source.open("rb") as f:
        expected=bytearray(base.read_at(f,SRC_FAT,FAT_SECTORS*512))
    for lba in (0,backup):expected[lba*512:(lba+1)*512]=patched
    if data!=expected:raise ValueError("relocated FAT readback mismatch")
    return hashlib.sha256(data).hexdigest()

def stage_ntfs(source, output, new_start):
    """Relocate the source NTFS partition into a private sparse trial file.

    Only the two BPB hidden-sector fields change; ARC and registry/disk ID
    migration are deliberately NOT performed here.
    """
    win, _, _, _ = source_geometry(source)
    if output.suffix!=".img" or output.exists() or output.is_symlink():
        raise ValueError("new regular image required")
    # A populated NTFS boot-sector checksum requires a separate checksum
    # implementation; do not silently invalidate it.
    if struct.unpack_from("<I",win,80)[0]:
        raise ValueError("nonzero NTFS boot checksum; relocation unsupported")
    patched=relocated_boot(win,new_start)
    length=WIN_SECTORS*512
    expected=hashlib.sha256()
    with source.open("rb") as src, output.open("xb") as dst:
        src.seek(SRC_WIN*512)
        dst.truncate(length)
        offset=0
        while offset<length:
            raw=src.read(min(1024**2,length-offset))
            if not raw:raise ValueError("short NTFS extent")
            if offset==0:raw=patched+raw[512:]
            if offset+len(raw)==length:raw=raw[:-512]+patched
            expected.update(raw)
            if raw != bytes(len(raw)):
                dst.seek(offset);dst.write(raw)
            offset+=len(raw)
        import os
        dst.flush();os.fsync(dst.fileno())
    with output.open("rb") as dst:
        if base.digest(dst,0,length)!=expected.hexdigest():
            raise ValueError("NTFS relocated readback mismatch")
    return expected.hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("source",type=Path);p.add_argument("output",type=Path)
    p.add_argument("--fat-start",type=int)
    p.add_argument("--ntfs-start",type=int)
    a=p.parse_args()
    if (a.fat_start is None)==(a.ntfs_start is None):
        p.error("choose exactly one partition")
    if a.ntfs_start is not None:
        sha=stage_ntfs(a.source,a.output,a.ntfs_start)
        print(json.dumps(dict(state="OFFLINE_NTFS_RELOCATION_ONLY",sha256=sha,
            ntfs_start=a.ntfs_start,blocked=["Windows setup completion", "ARC mapping",
            "disk signature and mounted-device migration", "hybrid GPT/MBR boot"]),indent=2))
        return
    sha=stage_fat(a.source,a.output,a.fat_start)
    print(json.dumps(dict(state="OFFLINE_FAT_RELOCATION_ONLY",sha256=sha,
                          fat_start=a.fat_start,
                          blocked=["Windows setup completion", "NTFS relocation",
                                   "ARC mapping", "hybrid MBR boot qualification"]),indent=2))
if __name__=="__main__":main()
