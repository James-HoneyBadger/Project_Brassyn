#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replace a pinned same-size HFS+ kernel in a NEW regular-file image.

No mounts, physical devices, filesystem metadata changes or general HFS+ writer.
The source must be a 64 MiB blessed HB Anarchy OSBoot image.
"""
import argparse
import hashlib
import plistlib
from pathlib import Path
import stat
import struct

SIZE = 64 * 1024 * 1024


def sha(data):
    return hashlib.sha256(data).hexdigest()


def regular(path):
    if not stat.S_ISREG(path.lstat().st_mode):
        raise ValueError("regular file required")
    return path


def inspect(data):
    if len(data) != SIZE or data[1024:1026] != b"H+":
        raise ValueError("expected 64 MiB HFS+ volume")
    v = data[1024:1536]
    bs = struct.unpack_from(">I", v, 40)[0]
    if bs != 4096:
        raise ValueError("unexpected allocation block size")
    def extents(buf, pos):
        return [struct.unpack_from(">II", buf, pos+8*j) for j in range(8)]
    def extent_bytes(rows):
        if any(a+n > SIZE//bs for a,n in rows):
            raise ValueError("extent outside volume")
        return b"".join(data[a*bs:(a+n)*bs] for a,n in rows if n)
    cat = extent_bytes(extents(v, 288))
    ns = struct.unpack_from(">H", cat, 32)[0]
    if ns < 512 or len(cat)%ns:
        raise ValueError("invalid catalog node size")
    records = {}
    for i in range(0,len(cat),ns):
        if cat[i+8] != 255:
            continue
        for j in range(struct.unpack_from(">H",cat,i+10)[0]):
            pos=i+struct.unpack_from(">H",cat,i+ns-2*(j+1))[0]
            ln,parent,n=struct.unpack_from(">HIH",cat,pos)
            name=cat[pos+8:pos+8+n*2].decode("utf-16be")
            rec=pos+ln+2
            typ=struct.unpack_from(">H",cat,rec)[0]
            if typ in (1,2):
                cid=struct.unpack_from(">I",cat,rec+8)[0]
                records[cid]=(parent,name,typ,rec)
    def child(parent,name,typ):
        ids=[cid for cid,r in records.items() if r[:3]==(parent,name,typ)]
        if len(ids)!=1:
            raise ValueError("ambiguous or missing catalog entry: "+name)
        return ids[0]
    def fork(cid):
        rec=records[cid][3]
        length,_,total=struct.unpack_from(">QII",cat,rec+88)
        rows=extents(cat,rec+104)
        if sum(n for _,n in rows)!=total or length>total*bs:
            raise ValueError("overflow extents or invalid file length")
        return length,rows
    sys=child(2,"System",1)
    lib=child(sys,"Library",1)
    core=child(lib,"CoreServices",1)
    boot=child(core,"boot.efi",2)
    config=child(core,"com.apple.Boot.plist",2)
    ids=struct.unpack_from(">6I",v,80)
    if (ids[0],ids[1],ids[5])!=(core,boot,core):
        raise ValueError("inconsistent blessing IDs")
    length,rows=fork(config)
    if plistlib.loads(extent_bytes(rows)[:length]).get("Kernel")!="mach_kernel":
        raise ValueError("unexpected boot target")
    length,rows=fork(child(2,"mach_kernel",2))
    used=[(a,n) for a,n in rows if n]
    if len(used)!=1 or length!=used[0][1]*bs:
        raise ValueError("kernel is not an exact single contiguous extent")
    start=used[0][0]*bs
    if not 1024+512<=start<start+length<=SIZE-1024:
        raise ValueError("kernel extent outside allowed area")
    return start,length,ids


def replace(source, old, new, dest, source_sha, old_sha, new_sha):
    s,o,n=[regular(x).read_bytes() for x in (source,old,new)]
    if [sha(x) for x in (s,o,n)]!=[source_sha,old_sha,new_sha]:
        raise ValueError("input SHA-256 mismatch")
    start,length,ids=inspect(s)
    if len(o)!=length or len(n)!=length or s[start:start+length]!=o or s.count(o)!=1:
        raise ValueError("old kernel not at pinned catalog extent")
    out=s[:start]+n+s[start+length:]
    if inspect(out)!=(start,length,ids):
        raise ValueError("catalog verification failed after replacement")
    with dest.open("xb") as f:
        f.write(out)
    if dest.read_bytes()!=out:
        raise ValueError("readback differs")
    print("HFS+ catalog, blessing IDs, plist and exact kernel extent verified.")
    print("OSBoot SHA-256:",sha(out))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ("source","old","new","dest"):
        p.add_argument(name,type=Path)
    for name in ("source_sha","old_sha","new_sha"):
        p.add_argument(name)
    replace(**vars(p.parse_args()))


if __name__=="__main__":
    main()
