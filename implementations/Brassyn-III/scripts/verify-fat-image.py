#!/usr/bin/env python3
"""Verify original payload directly in a regular MBR/FAT32 image (not a device)."""
import hashlib, stat, struct, sys
from pathlib import Path
image, manifest = map(Path,sys.argv[1:])
assert stat.S_ISREG(image.stat().st_mode)
with image.open("rb") as f:
    m=f.read(512); assert m[510:512]==b"\x55\xaa"
    e=m[446:462]; start,size=struct.unpack_from("<II",e,8)
    assert e[4] in (0xb,0xc) and start>0 and (start+size)*512<=image.stat().st_size
    f.seek(start*512); b=f.read(512); assert b[510:512]==b"\x55\xaa" and b[82:90]==b"FAT32   "
    bs,spc,res,nfat=struct.unpack_from("<HBHB",b,11); fatsz,root=struct.unpack_from("<IxxxxI",b,36)
    assert bs==512 and spc and root>=2 and fatsz>0
    fat=(start+res)*bs; data=(start+res+nfat*fatsz)*bs; end=(start+size)*bs
    f.seek(fat); table=f.read(fatsz*bs)
    def chain(c):
        seen=set(); out=bytearray()
        while 2<=c<0xffffff8:
            offset=data+(c-2)*spc*bs
            assert c not in seen and c*4+4<=len(table) and offset+spc*bs<=end
            seen.add(c); f.seek(offset); out.extend(f.read(spc*bs)); c=struct.unpack_from("<I",table,c*4)[0]&0xfffffff
        return bytes(out)
    files={}; lfn={}; directory=chain(root)
    for i in range(0,len(directory),32):
        d=directory[i:i+32]
        if d[0]==0: break
        if d[0]==0xe5: lfn={}; continue
        attr=d[11]
        if attr==15:
            lfn[d[0]&31]=(d[1:11]+d[14:26]+d[28:32]).decode("utf-16le"); continue
        short=d[:8].decode("ascii",errors="replace").rstrip(); ext=d[8:11].decode("ascii",errors="replace").rstrip()
        name=("".join(lfn[n] for n in sorted(lfn)).split("\x00")[0].rstrip("\uffff") if lfn else short+("."+ext if ext else "")); lfn={}
        if attr&0x18: continue
        c=struct.unpack_from("<H",d,20)[0]<<16|struct.unpack_from("<H",d,26)[0]; length=struct.unpack_from("<I",d,28)[0]
        files[name.lower()]=chain(c)[:length]
    for line in manifest.read_text().splitlines():
        expected,name=line.split(maxsplit=1)
        assert name.lower() in files,(name,list(files))
        assert hashlib.sha256(files[name.lower()]).hexdigest()==expected,name
        print(name,"SHA256 OK")
    print("RAW MBR/FAT32 IMAGE PASS")
