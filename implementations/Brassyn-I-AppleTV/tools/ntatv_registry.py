#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Relocate only existing NTATV MountedDevices binary IDs in a clean hive copy."""
import argparse
import struct
from pathlib import Path
import windows_layout as w
import ntatv_mapping as n
import install_image as b
import multiboot_stage as m
import uuid

def u32(x,p): return struct.unpack_from("<I",x,p)[0]
def u16(x,p): return struct.unpack_from("<H",x,p)[0]

def relocate(data,signature,nt_lba,fat_lba):
    if len(data)<4096 or data[:4]!=b"regf" or u32(data,4)!=u32(data,8):
        raise ValueError("not a clean registry hive")
    bins=u32(data,40)
    if bins%4096 or bins+4096>len(data):
        raise ValueError("invalid hive size")
    def cell(o):
        p=4096+o
        if o%8 or p+4>4096+bins: raise ValueError("bad cell offset")
        size=-struct.unpack_from("<i",data,p)[0]
        if size<8 or size%8 or p+size>4096+bins: raise ValueError("bad cell size")
        return data[p+4:p+size],p+4
    def name(k):
        if k[:2]!=b"nk" or len(k)<76 or 76+u16(k,72)>len(k):
            raise ValueError("invalid key")
        return k[76:76+u16(k,72)].decode("latin1" if u16(k,2)&32 else "utf-16le")
    seen=set()
    def children(o):
        if o in seen: raise ValueError("cyclic index")
        seen.add(o)
        c,_=cell(o); tag=c[:2]; count=u16(c,2)
        stride=4 if tag in (b"li",b"ri") else 8
        if tag not in (b"li",b"ri",b"lf",b"lh") or 4+count*stride>len(c):
            raise ValueError("invalid index")
        for i in range(count):
            child=u32(c,4+i*stride)
            if tag==b"ri": yield from children(child)
            else: yield cell(child)[0]
    root,_=cell(u32(data,36))
    name(root)
    keys=[k for k in children(u32(root,28)) if name(k).lower()=="mounteddevices"]
    if len(keys)!=1: raise ValueError("missing/duplicate MountedDevices")
    key=keys[0]; count=u32(key,36)
    values,_=cell(u32(key,40))
    if count*4>len(values): raise ValueError("bad value list")
    pairs=[n.mounted_device_mapping(signature,w.SRC_WIN,nt_lba),
           n.mounted_device_mapping(signature,w.SRC_FAT,fat_lba)]
    found=[[],[]]; edits=[]
    for i in range(count):
        v,_=cell(u32(values,4*i))
        if len(v)<20 or v[:2]!=b"vk" or 20+u16(v,2)>len(v):
            raise ValueError("bad value")
        label=v[20:20+u16(v,2)].decode("latin1" if u16(v,16)&1 else "utf-16le")
        if u32(v,4)!=12 or u32(v,12)!=3: continue
        raw,p=cell(u32(v,8))
        if len(raw)<12: raise ValueError("short data cell")
        for j,(old,new) in enumerate(pairs):
            if raw[:12]==old:
                found[j].append(label); edits.append((p,old,new))
    for j,labels in enumerate(found):
        letter="\\DosDevices\\"+("C:" if j==0 else "D:")
        # Exactly one drive letter and one volume GUID alias; no silent guesses.
        if len(labels)!=2 or letter not in labels or sum(x.startswith(r"\??\Volume{") for x in labels)!=1:
            raise ValueError("unexpected aliases: "+repr(labels))
    if len({p for p,_,_ in edits})!=len(edits): raise ValueError("shared data cells")
    out=bytearray(data)
    for p,old,new in edits:
        if out[p:p+12]!=old: raise ValueError("overlapping cells")
        out[p:p+12]=new
    return bytes(out),found

def main():
    a=argparse.ArgumentParser()
    a.add_argument("source",type=Path); a.add_argument("hive",type=Path); a.add_argument("out",type=Path)
    a.add_argument("mbr",type=Path)
    args=a.parse_args()
    _,_,_,sig=w.source_geometry(args.source)
    rows=[dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=label)
          for kind,label,lo,hi in [(b.EFI,"EFI",40,69671),(b.RECOVERY,"Recovery",69672,888823),
          (b.HFS,"OSBoot",888824,2732015),(b.HFS,"Media",2732016,312319663)]]
    entries=w.layout(m.layout(rows,312581808,14901248))
    nt,fat=entries[5:7]
    with args.source.open("rb") as f: mbr=n.hybrid_trial(entries,312581808,f.read(512))
    data=b.regular(args.hive).read_bytes()
    patched,labels=relocate(data,sig,nt["start"],fat["start"])
    for dest in (args.out,args.mbr):
        if dest.exists() or dest.is_symlink(): raise ValueError("output exists")
    for dest,content in ((args.out,patched),(args.mbr,mbr)):
        with dest.open("xb") as f: f.write(content)
    print("Disk signature",sig.hex(),"NTFS",nt["start"],"FAT",fat["start"])
    print("Patched aliases",labels)
    print("Changed bytes",sum(x!=y for x,y in zip(data,patched)))
if __name__=="__main__": main()
