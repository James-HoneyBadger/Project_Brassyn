# SPDX-License-Identifier: GPL-3.0-only
import json,struct,tempfile,unittest
from pathlib import Path
from ntatv_hid_latency import analyze

def packet(t,data):
    sec,usec=divmod(t//1000,1000000)
    p=bytearray(64);p[8]=ord('C');p[9]=1;p[10]=129
    struct.pack_into('<iII',p,28,0,len(data),64+len(data))
    return struct.pack('<IIII',sec,usec,64+len(data),64+len(data))+p+data

def fixture(root,keys,mouse):
    start=1_800_000_000_000_000_000
    events=[{'char':c,'send_ns':start+i*100000000,'release_ns':start+i*100000000+45000000} for i,c in enumerate('aa')]
    (root/'input-events.json').write_text(json.dumps({'events':events,'expected':['aa']}))
    hdr=struct.pack('<IHHIIII',0xa1b2c3d4,2,4,0,0,4160,220)
    (root/'kbd.pcap').write_bytes(hdr+b''.join(packet(start+off*1000000,bytes([0,0,key,0,0,0,0,0])) for off,key in keys))
    (root/'mouse.pcap').write_bytes(hdr+b''.join(packet(start+off*1000000,bytes([0,dx&255,dy&255,0])) for off,dx,dy in mouse))
class Tests(unittest.TestCase):
    def check_case(self,keys,mouse,passed):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);fixture(p,keys,mouse);r=analyze(p);self.assertEqual(r['passed'],passed,r)
    def test_exact(self):
        self.check_case([(8,4),(50,0),(108,4),(150,0)],[(9,2,1),(109,-1,0)],True)
    def test_missing_release(self):
        self.check_case([(8,4),(108,4),(150,0)],[(9,2,1),(109,-1,0)],False)
    def test_duplicate(self):
        self.check_case([(8,4),(20,0),(30,4),(50,0),(108,4),(150,0)],[(9,2,1),(109,-1,0)],False)
    def test_missing_mouse(self):
        self.check_case([(8,4),(50,0),(108,4),(150,0)],[(9,2,1)],False)
    def test_slow_input(self):
        self.check_case([(70,4),(85,0),(170,4),(185,0)],[(71,2,1),(171,-1,0)],False)
    def test_coalesced_mouse(self):
        self.check_case([(8,4),(50,0),(108,4),(150,0)],[(9,1,1)],False)
    def test_swapped_mouse_steps(self):
        self.check_case([(8,4),(50,0),(108,4),(150,0)],[(9,-1,0),(109,2,1)],False)
    def test_extra_zero_sum_mouse(self):
        self.check_case([(8,4),(50,0),(108,4),(150,0)],[(9,2,1),(10,1,0),(11,-1,0),(109,-1,0)],False)
    def test_final_key_stuck(self):
        self.check_case([(8,4),(50,0),(108,4)],[(9,2,1),(109,-1,0)],False)
if __name__=='__main__':unittest.main()
