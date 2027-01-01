#!/usr/bin/env python3
"""Build a regular-file Apple Recovery GPT image from a copied HFS+ volume.
No block-device access; loader and HFS contents are provided by the owner."""
import argparse, os, struct, uuid, zlib
from pathlib import Path
S=512
PSTART=2048
PLEN=131072
ENTRY_COUNT=128
ENTRY_SIZE=128
TABLE_SECTORS=32
RECOVERY=uuid.UUID("5265636f-7665-11aa-aa11-00306543ecac")
def crc(data): return zlib.crc32(data)&0xffffffff
def header(current,other,last,disk,table_lba,table_crc):
    p=bytearray(S)
    struct.pack_into("<8sIIIIQQQQ16sQIII",p,0,b"EFI PART",0x10000,92,0,0,current,other,34,last,disk.bytes_le,table_lba,ENTRY_COUNT,ENTRY_SIZE,table_crc)
    struct.pack_into("<I",p,16,crc(p[:92]))
    return p
def build(volume, dest, sectors):
    if not volume.is_file() or volume.is_symlink() or volume.stat().st_size!=PLEN*S:
        raise ValueError("expected exact 64 MiB regular-file HFS copy")
    if sectors<PSTART+PLEN+64 or sectors>0xffffffff:
        raise ValueError("invalid media size")
    if dest.exists() or dest.is_symlink(): raise ValueError("destination must be a new file")
    disk=uuid.uuid4(); part=uuid.uuid4(); table=bytearray(ENTRY_COUNT*ENTRY_SIZE)
    struct.pack_into("<16s16sQQQ",table,0,RECOVERY.bytes_le,part.bytes_le,PSTART,PSTART+PLEN-1,0)
    name="ATVRESCUE".encode("utf-16le"); table[56:56+len(name)]=name
    mbr=bytearray(S); mbr[446:462]=struct.pack("<B3sB3sII",0,b"\x00\x02\x00",0xee,b"\xff\xff\xff",1,sectors-1)
    mbr[510:512]=b"\x55\xaa"
    with dest.open("xb") as f:
        f.write(mbr); f.write(header(1,sectors-1,sectors-34,disk,2,crc(table))); f.write(table)
        f.seek(PSTART*S)
        with volume.open("rb") as v:
            while b:=v.read(1024*1024): f.write(b)
        f.seek((sectors-33)*S);f.write(table);f.write(header(sectors-1,1,sectors-34,disk,sectors-33,crc(table)))
        f.flush();os.fsync(f.fileno())
    print(f"Prepared {dest} ({sectors*S} logical bytes); Apple Recovery partition LBA {PSTART}, {PLEN} sectors")
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("volume",type=Path);p.add_argument("image",type=Path);p.add_argument("--sectors",type=int,default=262144);a=p.parse_args();build(a.volume,a.image,a.sectors)
