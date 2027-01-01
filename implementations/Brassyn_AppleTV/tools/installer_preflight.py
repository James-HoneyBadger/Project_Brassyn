# SPDX-License-Identifier: GPL-3.0-only
"""Read-only verification of an offline Honey Badger Computer candidate, never an installer."""
import argparse
import json
from pathlib import Path
import struct
import hashlib
import install_image as b
import multiboot_stage as m
import windows_layout as w

def check(image, manifest, allow_qemu_fixture=False):
    image = b.regular(image)
    meta = json.loads(b.regular(manifest).read_text())
    private = meta["include_brassyn"]
    if type(private) is not bool:
        raise ValueError("explicit profile required")
    names = ["EFI", "Recovery", "OSBoot", "HBU Payloads", "Mellivora HBFS"]
    types = [b.EFI, b.RECOVERY, b.HFS, m.PAYLOAD_TYPE, m.HBFS_TYPE]
    if private:
        names += ["HB Brassyn NTFS", "NTATV Boot FAT32"]
        types += [w.BASIC_DATA, w.BASIC_DATA]
    names += ["HBU Reserved"]
    types += [b.RESERVED]
    size = image.stat().st_size
    if size != meta["image_bytes"] or size % 512 or size < 68*512:
        raise ValueError("image size mismatch")
    pins = meta["partition_sha256"]
    if set(pins) != set(names[:-1]):
        raise ValueError("exact allocated partition pins required")
    with image.open("rb") as f:
        rows = b.read_gpt(f, size//512)
        fixture = b.read_at(f, 34, 22) == b"HBANARCHY-QEMU-ATA-V1\0"
        if fixture and not allow_qemu_fixture:
            raise ValueError("QEMU-only marker: not a physical installer")
        if rows != meta["partitions"] or [r["name"] for r in rows] != names or [r["type"] for r in rows] != list(map(str, types)):
            raise ValueError("GPT layout/profile mismatch")
        if any(a["end"] >= c["start"] for a,c in zip(rows, rows[1:])):
            raise ValueError("GPT order mismatch")
        def count(r):
            return r["end"]-r["start"]+1
        if count(rows[2])*512 != b.BOOT_BYTES or count(rows[4])*512 != m.HBFS_BYTES:
            raise ValueError("OSBoot or HBFS extent mismatch")
        mbr = b.read_at(f, 0, 512)
        if hashlib.sha256(mbr).hexdigest() != meta["mbr_sha256"]:
            raise ValueError("MBR pin mismatch")
        entries = [(mbr[i],mbr[i+4],*struct.unpack_from("<II",mbr,i+8)) for i in range(446,510,16)]
        empty = (0,0,0,0)
        if private:
            nt, fat = rows[5:7]
            if count(nt) != w.WIN_SECTORS or count(fat) != w.FAT_SECTORS or not any(mbr[440:444]):
                raise ValueError("Windows extent or disk signature mismatch")
            expected = [(128,7,nt["start"],count(nt)),(0,12,fat["start"],count(fat)),(0,238,1,nt["start"]-1),empty]
            win = b.read_at(f, nt["start"], 512)
            fb = b.read_at(f, fat["start"], 512)
            if (win[3:11] != b"NTFS    " or win[510:] != b"\x55\xaa" or
                struct.unpack_from("<H",win,11)[0] != 512 or
                struct.unpack_from("<I",win,28)[0] != nt["start"] or
                struct.unpack_from("<Q",win,40)[0] != count(nt)-1 or
                b.read_at(f,nt["end"],512) != win):
                raise ValueError("NTFS BPB mismatch")
            backup = struct.unpack_from("<H",fb,50)[0]
            reserved = struct.unpack_from("<H",fb,14)[0]
            if (fb[82:90] != b"FAT32   " or fb[510:] != b"\x55\xaa" or
                struct.unpack_from("<H",fb,11)[0] != 512 or
                struct.unpack_from("<I",fb,28)[0] != fat["start"] or
                struct.unpack_from("<I",fb,32)[0] != count(fat) or
                not 0 < backup < reserved <= count(fat) or
                b.read_at(f,fat["start"]+backup,512) != fb):
                raise ValueError("FAT32 BPB mismatch")
        else:
            expected = [(0,238,1,size//512-1),empty,empty,empty]
        if entries != expected:
            raise ValueError("MBR partition mapping mismatch")
        if b.read_at(f,rows[2]["start"]+2,2) not in (b"H+",b"HX"):
            raise ValueError("OSBoot HFS+ signature mismatch")
        cat = b.read_at(f,rows[3]["start"],512)
        if (cat[:8] != b"HBBOOT2\0" or struct.unpack_from("<II",cat,8) != (2,2 if private else 1)
            or struct.unpack_from("<I",cat,32)[0] != 1
            or (private and struct.unpack_from("<I",cat,120)[0] != 4)):
            raise ValueError("catalog profile mismatch")
        for r in rows[:-1]:
            if b.digest(f,r["start"]*512,count(r)*512) != pins[r["name"]]:
                raise ValueError("partition pin mismatch: "+r["name"])
    return {"state":"OFFLINE_EXTENTS_VERIFIED_NOT_INSTALL_READY",
            "include_brassyn":private,"qemu_fixture":fixture,"partitions_verified":names[:-1],
            "unverified":["physical EFI boot","runtime handoffs","restoration test","reserved space contents"]}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("image",type=Path)
    p.add_argument("manifest",type=Path,help="independently recorded expected layout and hashes")
    p.add_argument("--allow-qemu-fixture",action="store_true",help="audit an emulator-only image; never install it")
    args=p.parse_args()
    print(json.dumps(check(args.image,args.manifest,args.allow_qemu_fixture),indent=2))

if __name__ == "__main__":
    main()
