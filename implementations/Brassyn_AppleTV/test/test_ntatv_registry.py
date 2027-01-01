import struct,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import ntatv_registry as r
import ntatv_mapping as n
import windows_layout as w

def fixture():
    d=bytearray(8192);d[:4]=b"regf";struct.pack_into("<II",d,4,1,1)
    struct.pack_into("<I",d,40,4096);d[4096:4100]=b"hbin"
    struct.pack_into("<I",d,4104,4096)
    cursor=32
    def add(payload):
        nonlocal cursor
        size=(len(payload)+4+7)//8*8
        o=cursor; cursor+=size
        struct.pack_into("<i",d,4096+o,-size)
        d[4100+o:4100+o+len(payload)]=payload
        return o
    def key(label,child=None,vals=None):
        k=bytearray(76)+label.encode();k[:2]=b"nk"
        struct.pack_into("<H",k,2,32);struct.pack_into("<H",k,72,len(label))
        if child is not None:struct.pack_into("<II",k,20,1,0);struct.pack_into("<I",k,28,child)
        if vals is not None:struct.pack_into("<II",k,36,4,vals)
        return add(k)
    sig=b"ABCD"; offsets=[]; values=[]
    for drive,lba in (("C:",w.SRC_WIN),("D:",w.SRC_FAT)):
        for label in ("\\DosDevices\\"+drive,"\\??\\Volume{"+drive+"}"):
            payload=sig+struct.pack("<Q",lba*512)
            raw=add(payload);offsets.append(4100+raw)
            v=bytearray(20)+label.encode();v[:2]=b"vk"
            struct.pack_into("<HIIIH",v,2,len(label),12,raw,3,1)
            values.append(add(v))
    vl=add(struct.pack("<4I",*values)); md=key("MountedDevices",vals=vl)
    idx=add(struct.pack("<2sHI",b"li",1,md)); root=key("ROOT",child=idx)
    struct.pack_into("<I",d,36,root)
    struct.pack_into("<i",d,4096+cursor,4096-cursor)
    return bytes(d),offsets
class Registry(unittest.TestCase):
    def test_exact_mapping(self):
        data,offsets=fixture()
        out,labels=r.relocate(data,b"ABCD",2099200,33423360)
        expected=bytearray(data)
        for p,lba in zip(offsets,[2099200]*2+[33423360]*2):
            expected[p:p+12]=b"ABCD"+struct.pack("<Q",lba*512)
        self.assertEqual(out,expected)
        self.assertEqual([len(x) for x in labels],[2,2])
        with self.assertRaises(ValueError):r.relocate(out,b"ABCD",2099200,33423360)
        with self.assertRaises(ValueError):r.relocate(data,b"WRNG",2099200,33423360)
        dirty=bytearray(data);dirty[8]=2
        with self.assertRaises(ValueError):r.relocate(dirty,b"ABCD",2099200,33423360)
if __name__=="__main__":unittest.main()
