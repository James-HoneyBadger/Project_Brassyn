# SPDX-License-Identifier: GPL-3.0-only
import struct
from pathlib import Path
import sys
import unittest
import uuid
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import windows_layout as w
import install_image as b
import multiboot_stage as m

class LayoutTests(unittest.TestCase):
    def test_layout(self):
        rows=[dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=name)
              for kind,name,lo,hi in [(b.EFI,"EFI",40,69671),(b.RECOVERY,"Recovery",69672,888823),
                  (b.HFS,"OSBoot",888824,2732015),(b.HFS,"Media",2732016,312319663)]]
        prev=m.layout(rows,312581808,14901248)
        new=w.layout(prev)
        self.assertEqual(new[:5],prev[:5])
        self.assertEqual(new[5]["start"],2099200)
        self.assertEqual(new[6]["start"],33423360)
        self.assertTrue(all(a["end"]<c["start"] for a,c in zip(new,new[1:])))
        self.assertEqual(new[-1]["end"],312581774)
    def test_patch(self):
        original=bytes(range(256))*2
        patched=w.relocated_boot(original,33423360)
        self.assertEqual(patched[:28],original[:28])
        self.assertEqual(patched[32:],original[32:])
        self.assertEqual(struct.unpack_from("<I",patched,28)[0],33423360)
        with self.assertRaises(ValueError):w.relocated_boot(original,0)
if __name__=="__main__":unittest.main()
