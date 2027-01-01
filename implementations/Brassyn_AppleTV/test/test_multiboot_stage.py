# SPDX-License-Identifier: GPL-3.0-only
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
import uuid
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
import multiboot_stage as m
import install_image as b
from payload_fixture import archive, ntatv_fixture

class StageTests(unittest.TestCase):
    def test_catalog(self):
        build = Path(__file__).resolve().parents[1]/"build"
        k = (build/"mellivora-fixture.bin").read_bytes()
        data = dict(kernel=k, archive=archive(k),
                    ntatv=ntatv_fixture())
        with tempfile.TemporaryDirectory() as td:
            root=Path(td)
            files={n:root/n for n in data}
            for n,raw in data.items():
                files[n].write_bytes(raw)
            pins={n:hashlib.sha256(raw).hexdigest() for n,raw in data.items()}
            raw=m.catalog(files,pins,True)
            p=root/"cat.img";p.write_bytes(raw)
            for i in range(4):
                subprocess.run([str(build/"test_payload"),str(p),m.target_mode(i,True),str(i)],check=True)
            native_files={n:v for n,v in files.items() if n!="ntatv"}
            native_pins={n:v for n,v in pins.items() if n!="ntatv"}
            native=m.catalog(native_files,native_pins)
            self.assertEqual(struct.unpack_from("<I",native,12)[0],1)
            self.assertEqual(struct.unpack_from("<I",raw,12)[0],2)
            self.assertEqual((struct.unpack_from("<I",raw,32)[0],struct.unpack_from("<I",raw,120)[0]),(1,4))
            p.write_bytes(native)
            for i in range(4):
                subprocess.run([str(build/"test_payload"),str(p),m.target_mode(i,False),str(i)],check=True)
            self.assertNotIn(data["ntatv"],native)
            with self.assertRaises(ValueError):
                m.catalog(files,pins)
            with self.assertRaises(ValueError):
                m.catalog(native_files,native_pins,True)
            with self.assertRaises(ValueError):
                m.catalog(dict(files,vega=files["kernel"]),pins,True)
            files["kernel"].write_bytes(data["kernel"]+b"x")
            with self.assertRaisesRegex(ValueError,"hash mismatch"):
                m.catalog(files,pins,True)
    def test_partition_bounds(self):
        sectors=312581808
        rows=[dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=name)
              for kind,name,lo,hi in [(b.EFI,"EFI",40,69671),(b.RECOVERY,"Recovery",69672,888823),
                (b.HFS,"OSBoot",888824,2732015),(b.HFS,"Media",2732016,312319663)]]
        plan=m.layout(rows,sectors,32*1024**2)
        self.assertEqual(plan[:2],rows[:2])
        self.assertEqual(plan[2]["id"],rows[2]["id"])
        self.assertEqual((plan[4]["end"]-plan[4]["start"]+1)*512,m.HBFS_BYTES)
        self.assertTrue(all(a["end"]<c["start"] for a,c in zip(plan,plan[1:])))
        self.assertEqual(plan[-1]["end"],sectors-34)
        with self.assertRaises(ValueError):
            m.layout(rows,sectors,512)
        with self.assertRaises(ValueError):
            m.layout(rows,sectors,sectors*512)
if __name__=="__main__":
    unittest.main()
