#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate an offline hybrid MBR *trial* preserving Windows ARC partition 1."""
import struct
import uuid
from pathlib import Path
import sys
import windows_layout as w
import install_image as b

def chs(lba):
    c,r=divmod(lba,255*63)
    if c>1023:return b"\xfe\xff\xff"
    h,s=divmod(r,63)
    return bytes((h,(s+1)|((c>>2)&0xc0),c&255))

def entry(flag,kind,start,count):
    if not 0<start<=0xffffffff or not 0<count<=0xffffffff-start+1:
        raise ValueError("invalid MBR range")
    return struct.pack("<B3sB3sII",flag,chs(start),kind,chs(start+count-1),start,count)

def hybrid_trial(entries,capacity,source_mbr):
    # Preserve the original disk signature and only the owner's existing
    # BIOS stub. MBR slot 1 remains the Windows partition; slot 2 is FAT.
    # Protective range covers the preceding GPT/Apple/HBFS extents, not
    # the Windows volumes. GPT-aware firmware interpretation is unqualified.
    if len(source_mbr)!=512 or source_mbr[510:]!=b"\x55\xaa" or not any(source_mbr[440:444]):
        raise ValueError("invalid source MBR")
    if len(entries)!=8 or entries[5]["name"]!="HB Brassyn NTFS" or entries[6]["name"]!="NTATV Boot FAT32":
        raise ValueError("unexpected layout")
    nt,fat=entries[5:7]
    for row,size in [(nt,w.WIN_SECTORS),(fat,w.FAT_SECTORS)]:
        if row["type"]!=str(w.BASIC_DATA) or row["end"]-row["start"]+1!=size:
            raise ValueError("invalid Windows GPT extent")
    if not all(34<=e["start"]<=e["end"]<=capacity-34 for e in entries) or not all(a["end"]<c["start"] for a,c in zip(entries,entries[1:])):
        raise ValueError("overlapping or invalid GPT extents")
    out=bytearray(source_mbr[:446]+bytes(64)+b"\x55\xaa")
    out[446:462]=entry(0x80,7,nt["start"],w.WIN_SECTORS)
    out[462:478]=entry(0,12,fat["start"],w.FAT_SECTORS)
    out[478:494]=entry(0,0xee,1,nt["start"]-1)
    return bytes(out)

def mounted_device_mapping(signature,old_lba,new_lba):
    if len(signature)!=4 or not any(signature) or not 0<old_lba<new_lba:
        raise ValueError("unexpected mounted device mapping")
    return signature+struct.pack("<Q",old_lba*512), signature+struct.pack("<Q",new_lba*512)
