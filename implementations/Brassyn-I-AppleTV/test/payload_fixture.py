# SPDX-License-Identifier: GPL-3.0-only
"""Generated temporary test media only, not a physical disk writer."""
import hashlib
import struct
import zlib
def crc32c(data):
    crc=0xffffffff
    for b in data:
        crc^=b
        for _ in range(8):
            crc=(crc>>1)^(0x82f63b78 if crc&1 else 0)
    return crc^0xffffffff
def archive(kernel):
    name=b"/boot\0kernel.bin\0"
    body=struct.pack("<BBBBIII",5,10,1,0,len(kernel),0,12+16+len(name))+name+kernel
    return b"MVAR"+struct.pack("<II",1,crc32c(body))+body
def image(records,mode="valid"):
    """records = [(target id, primary bytes, aux bytes or None)]."""
    sector=bytearray(512);sector[:8]=b"HBBOOT2\0"
    struct.pack_into("<II",sector,8,2,len(records))
    payload=bytearray()
    def extent(data):
        lba=1+len(payload)//512
        payload.extend(data.ljust((len(data)+511)//512*512,b"\0"))
        return struct.pack("<II",lba,len(data))+hashlib.sha256(data).digest()
    for i,(target,primary,aux) in enumerate(records):
        pos=32+i*88
        struct.pack_into("<I",sector,pos,target)
        sector[pos+4:pos+44]=extent(primary)
        sector[pos+44:pos+84]=extent(aux) if aux else bytes(40)
    if mode=="bounds":struct.pack_into("<I",sector,36,0xffffffff)
    if mode=="overlap":struct.pack_into("<I",sector,76,1)
    struct.pack_into("<I",sector,16,zlib.crc32(sector))
    if mode=="bad-catalog":sector[16]^=1
    elif mode=="late-corrupt":
        # A non-header sector changes but the catalog digest remains unchanged.
        assert len(payload)>600
        payload[600]^=0xff
    return bytes(sector+payload)


def ntatv_fixture():
    """Synthetic mapped PE-shaped envelope; contains no Windows code."""
    data=bytearray(8192)
    struct.pack_into("<7I",data,0,0xfeedface,7,3,2,2,136,1)
    struct.pack_into("<2I16s8I",data,28,1,56,b"__PE_FILE__",0x110000,
                     0x2000,4096,4096,7,5,0,0)
    struct.pack_into("<4I",data,84,5,80,1,16)
    struct.pack_into("<I",data,84+56,0x110204)
    pe=memoryview(data)[4096:]
    pe[:2]=b"MZ"
    struct.pack_into("<I",pe,60,128)
    pe[128:132]=b"PE\0\0"
    struct.pack_into("<HHIIIHH",pe,132,332,1,0,0,0,224,0x30f)
    struct.pack_into("<H",pe,152,0x10b)
    struct.pack_into("<I",pe,168,0x204)
    struct.pack_into("<I",pe,180,0x110000)
    struct.pack_into("<I",pe,208,0x2000)
    pe[0x204:0x208]=b"\xfa\xf4\xeb\xfd"  # halt if run
    return bytes(data)
