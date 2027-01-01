# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import subprocess
import tempfile
import unittest
import struct
from payload_fixture import archive,image,ntatv_fixture
ROOT=Path(__file__).resolve().parents[1]
class FullPayloadTests(unittest.TestCase):
    def test_full(self):
        vega=(ROOT/"build/native-fixture.macho").read_bytes()
        basic=(ROOT/"build/basic-fixture.macho").read_bytes()
        nt=ntatv_fixture()
        bad_nt=bytearray(nt);struct.pack_into("<I",bad_nt,84+56,0x112000)
        kernel=(ROOT/"build/mellivora-fixture.bin").read_bytes()
        with tempfile.TemporaryDirectory() as work:
            path=Path(work)/"fixture.img"
            cases=[
                ([(2,vega,None)],"valid",1,"valid"),
                ([(2,vega,None)],"late-corrupt",1,"digest-bad"),
                ([(2,vega,None)],"bounds",1,"catalog-bad"),
                ([(2,vega,None)],"bad-catalog",1,"catalog-bad"),
                ([(1,kernel,archive(kernel))],"valid",0,"valid"),
                ([(1,kernel,archive(kernel+b"X"))],"valid",0,"format-bad"),
                ([(1,kernel,archive(kernel))],"overlap",0,"catalog-bad"),
                ([(3,basic,None)],"valid",2,"valid"),
                ([(3,vega,None)],"valid",2,"format-bad"),
                ([(4,nt,None)],"valid",3,"valid"),
                ([(4,vega,None)],"valid",3,"format-bad"),
                ([(4,bad_nt,None)],"valid",3,"format-bad")]
            for records,mode,target,expected in cases:
                with self.subTest(target=target,mode=mode,expected=expected):
                    path.write_bytes(image(records,mode))
                    subprocess.run([str(ROOT/"build/test_payload"),str(path),expected,str(target)],check=True)
