#!/usr/bin/env python3
"""Pack a disposable raw disk into the Brassyn III fixed-capacity sparse format."""
import argparse, struct, pathlib
B=65536
p=argparse.ArgumentParser()
p.add_argument('source',type=pathlib.Path)
p.add_argument('destination',type=pathlib.Path)
p.add_argument('--reserve-mib',type=int,default=256)
a=p.parse_args()
size=a.source.stat().st_size
if not 0<size<=32*2**30 or size%512 or a.reserve_mib<1: p.error('invalid disk size or reserve')
count=(size+B-1)//B
data=(512+count*4+B-1)//B*B
mapping=bytearray(count*4)
zero=bytes(B)
reserve=a.reserve_mib*2**20//B
used=0
if data+reserve*B>0xffffffff: p.error("FAT32 capacity exceeded by reserve")
with a.source.open('rb') as src,a.destination.open('xb') as dst:
 dst.seek(data)
 for i in range(count):
  block=src.read(B).ljust(B,b'\0')
  if block!=zero:
   used+=1
   if data+(used+reserve)*B>0xffffffff: raise ValueError('FAT32 capacity exceeded')
   struct.pack_into('<I',mapping,i*4,used)
   dst.write(block)
 slots=used+reserve
 dst.truncate(data+slots*B)
 dst.seek(0)
 dst.write(struct.pack('<8sIIIIQ',b'HBSPARSE',1,B,count,slots,size))
 dst.seek(512); dst.write(mapping)
print(f'Logical bytes={size}, allocated blocks={used}, reserve blocks={reserve}, container bytes={a.destination.stat().st_size}')
