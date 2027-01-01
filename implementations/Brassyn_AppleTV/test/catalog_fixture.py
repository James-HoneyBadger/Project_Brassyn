# SPDX-License-Identifier: GPL-3.0-only
"""Small generated media for tests only; never deploy it to a real drive."""
from pathlib import Path
import struct
import zlib

def image(macho, mode="valid"):
    header=bytearray(512)
    header[:8]=b"HBBOOT1\0"
    struct.pack_into("<II",header,8,1,4)
    payload=bytearray()
    def extent(data):
        lba=1+len(payload)//512
        padded=data.ljust((len(data)+511)//512*512,b"\0")
        payload.extend(padded)
        return lba,len(data),zlib.crc32(padded[:512])
    kernel=extent((b"\xeb\x08MVATV1G1" if mode!="guard-bad" else b"\xeb\x08NOTGUARD")+b"not executable")
    archive=extent(b"MVAR"+struct.pack("<II",1,0)+b"synthetic header only")
    vega_image=bytearray(macho)
    if mode=="macho-bad":
        # Header checksum is intentionally regenerated: malformed entry
        # must be rejected by the format adapter, not just the checksum.
        struct.pack_into("<I",vega_image,28+248+56,0x100000)
    vega=extent(bytes(vega_image))
    basic=extent(macho)
    brassyn=extent(macho)
    for i,(primary,aux) in enumerate(((kernel,archive),(vega,(0,0,0)),(basic,(0,0,0)),(brassyn,(0,0,0)))):
        struct.pack_into("<8I",header,32+i*32,i+1,*primary,*aux,0)
    if mode=="overlap":
        struct.pack_into("<I",header,32+32+4,kernel[0])
    elif mode=="duplicate":
        struct.pack_into("<I",header,32+32,1)
    elif mode=="bounds":
        struct.pack_into("<I",header,32+32+4,0xffffffff)
    struct.pack_into("<I",header,16,zlib.crc32(header))
    if mode=="bad": header[16]^=1
    elif mode=="foreign":header[:8]=b"FOREIGN!"
    elif mode=="payload-bad":payload[(vega[0]-1)*512]^=1
    return bytes(header+payload)
