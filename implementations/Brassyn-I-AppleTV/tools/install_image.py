#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Prepare a *regular-file* internal Apple TV disk image, never a block device.

The first-stage candidate preserves the original EFI and Recovery slices,
replaces OSBoot with the supplied HB_Boot HFS+ volume and reserves the remaining
space. No disk writer, OS installation claims, hybrid MBR or physical I/O.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import stat
import struct
import uuid
import zlib

SECTOR = 512
ALIGN = 2048
TABLE_BYTES = 16384
BOOT_BYTES = 64 * 1024**2
EFI = uuid.UUID("c12a7328-f81f-11d2-ba4b-00a0c93ec93b")
RECOVERY = uuid.UUID("5265636f-7665-11aa-aa11-00306543ecac")
HFS = uuid.UUID("48465300-0000-11aa-aa11-00306543ecac")
RESERVED = uuid.UUID("d1e8203c-760e-4e18-bbd2-16657a9a7ae2")


def regular(path):
    if not stat.S_ISREG(path.lstat().st_mode):
        raise ValueError(f"not a regular file: {path}")
    return path


def read_at(f, lba, size):
    f.seek(lba * SECTOR)
    data = f.read(size)
    if len(data) != size:
        raise ValueError("short read")
    return data


def crc(data):
    return zlib.crc32(data) & 0xffffffff


def digest(f, offset, length):
    f.seek(offset)
    h = hashlib.sha256()
    while length:
        b = f.read(min(length, 1024**2))
        if not b:
            raise ValueError("short digest input")
        h.update(b)
        length -= len(b)
    return h.hexdigest()


def header(f, lba, sectors):
    h = read_at(f, lba, SECTOR)
    fields = struct.unpack_from("<8sIIIIQQQQ16sQIII", h)
    magic, ver, size, checksum, reserved, current, other, first, last, disk, table_lba, n, es, tc = fields
    if (magic != b"EFI PART" or ver != 65536 or size != 92 or reserved or
        current != lba or other != (sectors-1 if lba == 1 else 1) or
        first < 34 or last > sectors-34 or first > last or
        n != 128 or es != 128 or table_lba != (2 if lba == 1 else sectors-33)):
        raise ValueError("invalid GPT geometry")
    copy = bytearray(h[:size])
    struct.pack_into("<I", copy, 16, 0)
    if crc(copy) != checksum:
        raise ValueError("GPT header CRC mismatch")
    table = read_at(f, table_lba, TABLE_BYTES)
    if crc(table) != tc:
        raise ValueError("GPT table CRC mismatch")
    return fields, table


def parse_table(table, first, last):
    entries = []
    ids = set()
    for offset in range(0, len(table), 128):
        e = table[offset:offset+128]
        if e[:16] == bytes(16):
            continue
        kind, unique, start, end, flags = struct.unpack_from("<16s16sQQQ", e)
        if not first <= start <= end <= last or unique == bytes(16) or unique in ids:
            raise ValueError("invalid GPT entry")
        ids.add(unique)
        entries.append(dict(type=str(uuid.UUID(bytes_le=kind)), id=str(uuid.UUID(bytes_le=unique)),
                            start=start, end=end, flags=flags,
                            name=e[56:].decode("utf-16le").rstrip("\0")))
    ordered = sorted(entries, key=lambda e:e["start"])
    if any(a["end"] >= b["start"] for a,b in zip(ordered,ordered[1:])):
        raise ValueError("overlapping GPT entries")
    return entries


def read_gpt(f, sectors):
    if read_at(f, 0, SECTOR)[510:] != b"\x55\xaa":
        raise ValueError("missing MBR")
    a, tab = header(f, 1, sectors)
    b, backup = header(f, sectors-1, sectors)
    if tab != backup or a[7:10] != b[7:10]:
        raise ValueError("primary/backup GPT disagreement")
    return parse_table(tab, a[7], a[8])


def verified_backup(root):
    meta = json.loads(regular(root/"VERIFIED.json").read_text())
    name = meta["image"]
    if Path(name).name != name or not name.endswith(".raw"):
        raise ValueError("invalid image filename")
    path = regular(root/name)
    size = meta["size"]
    if not isinstance(size, int) or size % SECTOR or size != path.stat().st_size:
        raise ValueError("backup size mismatch")
    # Confirm independently against the acquisition's every-chunk manifest.
    rows = [json.loads(line) for line in regular(root/"chunks.jsonl").read_text().splitlines()]
    off = 0
    whole = hashlib.sha256()
    with path.open("rb") as f:
        for row in rows:
            n = row["bytes"]
            if row["offset"] != off or not 0 < n <= 256*1024**2 or off+n > size:
                raise ValueError("invalid acquisition manifest")
            sha = hashlib.sha256()
            md5 = hashlib.md5()
            left = n
            while left:
                data = f.read(min(left, 1024**2))
                if not data:
                    raise ValueError("short backup")
                sha.update(data); md5.update(data); whole.update(data)
                left -= len(data)
            if sha.hexdigest() != row["sha256"] or md5.hexdigest() != row["md5"]:
                raise ValueError("backup checksum mismatch")
            off += n
        if off != size or whole.hexdigest() != meta["sha256"]:
            raise ValueError("incomplete or changed backup")
        entries = read_gpt(f,size//SECTOR)
    return path,size//SECTOR,entries


def plan(entries, sectors):
    if len(entries) != 4 or [e["type"] for e in entries] != [str(EFI),str(RECOVERY),str(HFS),str(HFS)]:
        raise ValueError("unexpected factory layout; manual review required")
    if [e["name"] for e in entries] != ["EFI","Recovery","OSBoot","Media"]:
        raise ValueError("unexpected factory partition labels")
    efi,recovery,stock,_ = entries
    start = stock["start"]
    end = start + BOOT_BYTES//SECTOR - 1
    if end > stock["end"]:
        raise ValueError("original OSBoot slice too small")
    free = (end+1+ALIGN-1)//ALIGN*ALIGN
    last = sectors-34
    if free >= last:
        raise ValueError("no HBU data space")
    # Explicitly not HBFS or NTFS until those installation paths are supported.
    def new(kind,name,lo,hi):
        return dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=name)
    return [efi,recovery,dict(stock,end=end),new(RESERVED,"HBU Reserved",free,last)]


def table_for(entries):
    table = bytearray(TABLE_BYTES)
    for i,e in enumerate(entries):
        p=i*128
        struct.pack_into("<16s16sQQQ",table,p,uuid.UUID(e["type"]).bytes_le,
                         uuid.UUID(e["id"]).bytes_le,e["start"],e["end"],e["flags"])
        name=e["name"].encode("utf-16le")
        table[p+56:p+56+len(name)]=name
    return table


def make_header(current,other,table_lba,sectors,disk,table):
    h=bytearray(SECTOR)
    struct.pack_into("<8sIIIIQQQQ16sQIII",h,0,b"EFI PART",65536,92,0,0,current,other,
                     34,sectors-34,disk.bytes_le,table_lba,128,128,crc(table))
    struct.pack_into("<I",h,16,crc(h[:92]))
    return h


def copy_slice(src,dst,offset,length):
    src.seek(offset);dst.seek(offset)
    while length:
        data=src.read(min(length,1024**2))
        if not data:
            raise ValueError("short partition read")
        dst.write(data);length-=len(data)


def assemble(source, volume, output, sectors, entries, expected_boot):
    regular(source);regular(volume)
    if volume.stat().st_size != BOOT_BYTES:
        raise ValueError("expected 64 MiB proven HFS+ volume")
    with volume.open("rb") as f:
        if read_at(f,2,2) not in (b"H+",b"HX") or digest(f,0,BOOT_BYTES)!=expected_boot:
            raise ValueError("boot volume signature or digest mismatch")
    if output.suffix != ".img" or output.exists() or output.is_symlink():
        raise ValueError("output must be a new .img file")
    tab=table_for(entries);disk=uuid.uuid4()
    mbr=bytearray(SECTOR)
    struct.pack_into("<B3sB3sII",mbr,446,0,b"\0\x02\0",0xee,b"\xff\xff\xff",1,sectors-1)
    mbr[510:]=b"\x55\xaa"
    checks=[]
    with source.open("rb") as src,volume.open("rb") as boot,output.open("xb") as out:
        out.truncate(sectors*SECTOR)
        out.write(mbr);out.write(make_header(1,sectors-1,2,sectors,disk,tab));out.write(tab)
        for e in entries[:2]:
            pos=e["start"]*SECTOR;n=(e["end"]-e["start"]+1)*SECTOR
            checks.append((pos,n,digest(src,pos,n)))
            copy_slice(src,out,pos,n)
        pos=entries[2]["start"]*SECTOR
        out.seek(pos)
        while data:=boot.read(1024**2):out.write(data)
        checks.append((pos,BOOT_BYTES,expected_boot))
        out.seek((sectors-33)*SECTOR);out.write(tab)
        out.write(make_header(sectors-1,1,sectors-33,sectors,disk,tab))
        out.flush();os.fsync(out.fileno())
    with output.open("rb") as out:
        if read_gpt(out,sectors)!=entries:
            raise ValueError("candidate GPT mismatch")
        for pos,n,sha in checks:
            if digest(out,pos,n)!=sha:
                raise ValueError("candidate partition readback mismatch")
    return {"state":"OFFLINE_BOOTSTRAP_ONLY","bytes":sectors*SECTOR,"partitions":entries,
            "boot_sha256":expected_boot,"verified_extents":checks,
            "blocked":["physical internal boot","persistent HBFS",
                       "NTATV/Windows partition integration"]}


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("backup",type=Path);p.add_argument("boot_volume",type=Path)
    p.add_argument("output",type=Path);p.add_argument("--boot-sha256",required=True)
    a=p.parse_args()
    source,sectors,original=verified_backup(a.backup)
    report=assemble(source,a.boot_volume,a.output,sectors,plan(original,sectors),a.boot_sha256)
    with a.output.with_suffix(".json").open("x") as f:json.dump(report,f,indent=2)
    print(json.dumps(report,indent=2))
if __name__=="__main__":main()
