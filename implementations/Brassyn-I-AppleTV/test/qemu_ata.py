# SPDX-License-Identifier: GPL-3.0-only
"""QEMU only: disposable IDE image, exact partition write/readback and guard."""
from pathlib import Path
import subprocess
import tempfile
import sys
import uuid
from qemu_support import firmware
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import install_image as b
import multiboot_stage as m
def main():
    with tempfile.TemporaryDirectory(prefix="hb-ata-") as tmp:
        work=Path(tmp)
        firmware(work,(ROOT/"build/mach_kernel.ata-qemu").read_bytes(),640,480)
        disk=work/"scratch.img"
        original=bytearray(32768*512)
        original[2048*512:2048*512+15]=b"HBATA-QEMU-ONLY"
        part=dict(type=str(m.HBFS_TYPE),id=str(uuid.uuid4()),name="Mellivora HBFS",
                  start=2048,end=10239,flags=0)
        table=b.table_for([part]);ident=uuid.uuid4()
        original[512:1024]=b.make_header(1,32767,2,32768,ident,table)
        original[1024:1024+len(table)]=table
        original[(32768-33)*512:(32768-1)*512]=table
        original[-512:]=b.make_header(32767,1,32768-33,32768,ident,table)
        disk.write_bytes(original)
        p=subprocess.run(["qemu-system-i386","-machine","pc,accel=tcg","-m","320",
          "-kernel",str(work/"smoke.elf"),"-display","none","-serial","none","-monitor","none",
          "-nic","none","-no-reboot","-device","isa-debug-exit,iobase=0xf4,iosize=4",
          "-drive",f"file={disk},if=ide,index=0,format=raw"],timeout=30)
        assert p.returncode==33,p.returncode
        offset=(2048+8191)*512
        original[offset:offset+512]=bytes((i^0x5a)&255 for i in range(512))
        assert disk.read_bytes()==original
        print("PASS: LBA48 ATA PIO write, flush, exact readback, all other sectors unchanged")
if __name__=="__main__":main()
