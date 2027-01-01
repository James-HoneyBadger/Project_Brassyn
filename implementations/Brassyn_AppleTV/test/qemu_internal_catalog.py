#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Verify installed native payloads from GPT ATA, without USB storage or writes."""
from pathlib import Path
import subprocess
import sys
import tempfile
import uuid
from qemu_support import firmware
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import install_image as b
import multiboot_stage as m

def main():
    catalog=Path(sys.argv[1]).read_bytes()
    cap=4194304
    rows=[dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=name)
          for kind,name,lo,hi in [(b.EFI,"EFI",40,69671),(b.RECOVERY,"Recovery",69672,888823),
          (b.HFS,"OSBoot",888824,2732015),(b.HFS,"Media",2732016,cap-34)]]
    entries=m.layout(rows,cap,len(catalog))
    table=b.table_for(entries);uid=uuid.uuid4()
    with tempfile.TemporaryDirectory(prefix="hb-internal-") as t:
        work=Path(t);disk=work/"disk.img"
        with disk.open("xb") as f:
            f.truncate(cap*512);f.seek(510);f.write(bytes((0x55,0xaa)))
            f.write(b.make_header(1,cap-1,2,cap,uid,table));f.write(table)
            f.seek(entries[3]["start"]*512);f.write(catalog)
            f.seek((cap-33)*512);f.write(table);f.write(b.make_header(cap-1,1,cap-33,cap,uid,table))
        with disk.open("rb") as f:
            assert b.read_gpt(f,cap)==entries
            before=b.digest(f,0,cap*512)
        firmware(work,(ROOT/"build/mach_kernel.internal-catalog-qemu").read_bytes(),640,480)
        result=subprocess.run(["qemu-system-i386","-machine","pc,accel=tcg","-m","320",
          "-kernel",str(work/"smoke.elf"),"-display","none","-serial","none","-monitor","none",
          "-nic","none","-no-reboot","-device","isa-debug-exit,iobase=0xf4,iosize=4",
          "-drive",f"file={disk},if=ide,index=0,format=raw,snapshot=on"],timeout=180)
        assert result.returncode==33,result.returncode
        with disk.open("rb") as f: assert before==b.digest(f,0,cap*512)
        print("PASS: selected Mellivora and optional Brassyn payloads validated over internal ATA; disk unchanged")
if __name__=="__main__":main()
