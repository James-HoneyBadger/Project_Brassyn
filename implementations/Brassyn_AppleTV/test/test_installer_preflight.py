# SPDX-License-Identifier: GPL-3.0-only
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
import uuid
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import installer_preflight as p
import install_image as b
import multiboot_stage as m
import windows_layout as w
import ntatv_mapping as mapping

class PreflightTests(unittest.TestCase):
    def fixture(self, root, private):
        sectors=500
        names=["EFI","Recovery","OSBoot","HBU Payloads","Mellivora HBFS"]
        types=[b.EFI,b.RECOVERY,b.HFS,m.PAYLOAD_TYPE,m.HBFS_TYPE]
        sizes=[4,4,8,4,8]
        if private:
            names+=["HB Brassyn NTFS","NTATV Boot FAT32"]
            types+=[w.BASIC_DATA,w.BASIC_DATA]
            sizes+=[16,16]
        names+=["HBU Reserved"];types+=[b.RESERVED];sizes+=[100]
        rows=[];start=40
        for name,kind,size in zip(names,types,sizes):
            rows.append(dict(name=name,type=str(kind),id=str(uuid.uuid4()),start=start,end=start+size-1,flags=0))
            start+=size
        tab=b.table_for(rows);disk=uuid.uuid4()
        mbr=bytearray(512);mbr[510:]=b"\x55\xaa"
        if private:
            mbr[440:444]=b"TEST"
            mbr=mapping.hybrid_trial(rows,sectors,mbr)
        else:
            struct.pack_into("<B3sB3sII",mbr,446,0,b"\0\0\0",238,b"\0\0\0",1,sectors-1)
        image=root/"candidate.img"
        with image.open("xb") as f:
            f.truncate(sectors*512)
            f.write(mbr);f.write(b.make_header(1,sectors-1,2,sectors,disk,tab));f.write(tab)
            f.seek((sectors-33)*512);f.write(tab);f.write(b.make_header(sectors-1,1,sectors-33,sectors,disk,tab))
            f.seek((rows[2]["start"]+2)*512);f.write(b"H+")
            f.seek(rows[3]["start"]*512);f.write(b"HBBOOT2\0"+struct.pack("<II",2,2 if private else 1))
            f.seek(rows[3]["start"]*512+32);f.write(struct.pack("<I",1))
            if private:
                f.seek(rows[3]["start"]*512+120);f.write(struct.pack("<I",4))
            if private:
                nt,fat=rows[5:7]
                win=bytearray(512);win[3:11]=b"NTFS    ";win[510:]=b"\x55\xaa"
                struct.pack_into("<H",win,11,512);struct.pack_into("<I",win,28,nt["start"]);struct.pack_into("<Q",win,40,15)
                for lba in (nt["start"],nt["end"]): f.seek(lba*512);f.write(win)
                fb=bytearray(512);fb[82:90]=b"FAT32   ";fb[510:]=b"\x55\xaa"
                struct.pack_into("<H",fb,11,512);struct.pack_into("<H",fb,14,8);struct.pack_into("<I",fb,28,fat["start"]);struct.pack_into("<I",fb,32,16);struct.pack_into("<H",fb,50,6)
                for lba in (fat["start"],fat["start"]+6):f.seek(lba*512);f.write(fb)
        with image.open("rb") as f:
            pins={r["name"]:b.digest(f,r["start"]*512,(r["end"]-r["start"]+1)*512) for r in rows[:-1]}
        meta=dict(include_brassyn=private,image_bytes=sectors*512,partitions=rows,partition_sha256=pins,mbr_sha256=hashlib.sha256(mbr).hexdigest())
        manifest=root/"pins.json";manifest.write_text(json.dumps(meta))
        return image,manifest,rows,meta

    def test_profiles_and_tampering(self):
        with patch.object(b,"BOOT_BYTES",4096),patch.object(m,"HBFS_BYTES",4096),patch.object(w,"WIN_SECTORS",16),patch.object(w,"FAT_SECTORS",16):
            for private in (False,True):
                with tempfile.TemporaryDirectory() as tmp:
                    image,manifest,rows,meta=self.fixture(Path(tmp),private)
                    old=image.read_bytes()
                    self.assertEqual(p.check(image,manifest)["include_brassyn"],private)
                    self.assertEqual(image.read_bytes(),old)
                    with image.open("r+b") as f:
                        f.seek(34*512);f.write(b"HBANARCHY-QEMU-ATA-V1\0")
                    with self.assertRaisesRegex(ValueError,"QEMU-only marker"):p.check(image,manifest)
                    self.assertTrue(p.check(image,manifest,True)["qemu_fixture"])
                    image.write_bytes(old)
                    meta["include_brassyn"]=not private;manifest.write_text(json.dumps(meta))
                    with self.assertRaises(ValueError):p.check(image,manifest)
                    meta["include_brassyn"]=private;manifest.write_text(json.dumps(meta))
                    with image.open("r+b") as f:
                        f.seek(rows[0]["start"]*512);f.write(b"X")
                    with self.assertRaisesRegex(ValueError,"partition pin mismatch"):p.check(image,manifest)
                    link=Path(tmp)/"link.img";link.symlink_to(image)
                    with self.assertRaises(ValueError):p.check(link,manifest)

if __name__=="__main__":unittest.main()
