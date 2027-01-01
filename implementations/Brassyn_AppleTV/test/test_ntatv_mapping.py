import struct,sys,unittest,uuid
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import ntatv_mapping as n
import windows_layout as w
import install_image as b
import multiboot_stage as m
class Mapping(unittest.TestCase):
    def test_trial(self):
        rows=[dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=name)
              for kind,name,lo,hi in [(b.EFI,"EFI",40,69671),(b.RECOVERY,"Recovery",69672,888823),
                  (b.HFS,"OSBoot",888824,2732015),(b.HFS,"Media",2732016,312319663)]]
        entries=w.layout(m.layout(rows,312581808,14901248))
        src=bytearray(512);src[440:444]=b"ABCD";src[510:]=b"\x55\xaa"
        out=n.hybrid_trial(entries,312581808,src)
        self.assertEqual(out[440:444],b"ABCD")
        self.assertEqual([(out[i],out[i+4],*struct.unpack_from("<II",out,i+8)) for i in range(446,510,16)],
            [(128,7,2099200,31324160),(0,12,33423360,131072),(0,238,1,2099199),(0,0,0,0)])
        old,new=n.mounted_device_mapping(b"ABCD",2048,2099200)
        self.assertEqual(struct.unpack("<Q",old[4:])[0],1048576)
        self.assertEqual(struct.unpack("<Q",new[4:])[0],2099200*512)
        entries[6]["start"]=entries[5]["start"]
        with self.assertRaises(ValueError):n.hybrid_trial(entries,312581808,src)
if __name__=="__main__":unittest.main()
