# SPDX-License-Identifier: GPL-3.0-only
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import uuid
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import install_image as m

class InstallerTests(unittest.TestCase):
    def test_offline_bootstrap(self):
        # Small synthetic disk, 64 MiB boot slice; no actual device access.
        sectors=160000
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            backup=root/"factory.raw"
            entries=[
                dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=name)
                for kind,name,lo,hi in [(m.EFI,"EFI",40,99),(m.RECOVERY,"Recovery",100,199),
                    (m.HFS,"OSBoot",2048,143359),(m.HFS,"Media",143360,sectors-34)]]
            table=m.table_for(entries);disk=uuid.uuid4()
            with backup.open("xb") as f:
                f.truncate(sectors*512)
                f.seek(510);f.write(b"\x55\xaa")
                f.write(m.make_header(1,sectors-1,2,sectors,disk,table));f.write(table)
                f.seek(40*512);f.write(b"E"*60*512)
                f.write(b"R"*100*512)
                f.seek((sectors-33)*512);f.write(table);f.write(m.make_header(sectors-1,1,sectors-33,sectors,disk,table))
            original=backup.read_bytes()
            sha=hashlib.sha256(original).hexdigest()
            md5=hashlib.md5(original).hexdigest()
            (root/"VERIFIED.json").write_text(json.dumps(dict(image=backup.name,size=len(original),sha256=sha)))
            (root/"chunks.jsonl").write_text(json.dumps(dict(offset=0,bytes=len(original),sha256=sha,md5=md5))+"\n")
            source,n,old=m.verified_backup(root)
            self.assertEqual(old,entries)
            new=m.plan(old,n)
            self.assertEqual(new[:2],entries[:2])
            self.assertEqual(new[2]["name"],"OSBoot")
            self.assertEqual(new[2]["id"],entries[2]["id"])
            self.assertEqual(new[3]["name"],"HBU Reserved")
            volume=root/"boot.hfs"
            with volume.open("xb") as f:
                f.truncate(m.BOOT_BYTES);f.seek(1024);f.write(b"H+")
            with volume.open("rb") as f:
                vhash=m.digest(f,0,m.BOOT_BYTES)
            output=root/"candidate.img"
            report=m.assemble(source,volume,output,n,new,vhash)
            self.assertEqual(report["state"],"OFFLINE_BOOTSTRAP_ONLY")
            self.assertEqual(backup.read_bytes(),original)
            with output.open("rb") as f:
                self.assertEqual(m.read_gpt(f,n),new)
                self.assertEqual(m.read_at(f,40,60*512),b"E"*60*512)
                self.assertEqual(m.read_at(f,100,100*512),b"R"*100*512)
            with self.assertRaises(ValueError):
                m.assemble(source,volume,output,n,new,vhash)
            with self.assertRaises(ValueError):
                m.assemble(source,volume,root/"bad.img",n,new,"0"*64)
            incomplete=root/"other";incomplete.mkdir()
            with self.assertRaises(FileNotFoundError):
                m.verified_backup(incomplete)
            with backup.open("r+b") as f:
                f.seek(40*512);f.write(b"x")
            with self.assertRaisesRegex(ValueError,"checksum"):
                m.verified_backup(root)
            with output.open("r+b") as f:
                f.seek((sectors-1)*512+16);f.write(b"\0"*4)
            with output.open("rb") as f:
                with self.assertRaisesRegex(ValueError,"CRC"):
                    m.read_gpt(f,n)
    def test_layout_guards(self):
        with self.assertRaises(ValueError):m.plan([],312581808)
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);p=root/"link";p.symlink_to("/dev/null")
            with self.assertRaises(ValueError):m.regular(p)
            with self.assertRaises(ValueError):m.regular(Path("/dev/null"))

if __name__=="__main__":unittest.main()
