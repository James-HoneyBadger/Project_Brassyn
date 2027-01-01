#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Boot twice against one disposable GPT IDE image; check HBFS persistence."""
import os, json, socket, struct, subprocess, tempfile, time, sys, uuid
from pathlib import Path
from qemu_support import firmware, command, FB
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import install_image as b
import multiboot_stage as m
BI=0x046f0000
CAP=1064960
START=2048
COUNT=1048576

def boot(w,disk,second):
    with tempfile.TemporaryDirectory(dir=w) as td:
        x=Path(td)
        firmware(x,(ROOT/("build/mach_kernel.g3-multiboot-qemu" if os.getenv("HBBOOT_COMBINED") else "build/mach_kernel.persistent-qemu")).read_bytes(),1280,720,resident=True)
        cmd=["qemu-system-i386","-machine","pc,accel=tcg","-cpu","qemu32","-m","320",
             "-kernel",str(x/"smoke.elf"),"-display","none","-serial","none","-monitor","none",
             "-nic","none","-no-reboot","-no-shutdown","-usb","-device","usb-kbd,id=kbd,port=1",
             "-drive",f"file={disk},if=ide,index=0,format=raw",
             "-qmp",f"unix:{x/'qmp.sock'},server=on,wait=off"]
        proc=subprocess.Popen(cmd,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        try:
            with socket.socket(socket.AF_UNIX) as s:
                s.settimeout(10);deadline=time.monotonic()+30
                while True:
                    try:s.connect(str(x/"qmp.sock"));break
                    except (FileNotFoundError,ConnectionRefusedError):
                        if time.monotonic()>deadline:raise
                        time.sleep(.1)
                with s.makefile("rwb",buffering=0) as q:
                    assert "QMP" in json.loads(q.readline());command(q,"qmp_capabilities")
                    def mem(addr,n):
                        p=x/"mem.bin";command(q,"pmemsave",{"val":addr,"size":n,"filename":str(p)})
                        return p.read_bytes()
                    def u32(addr):return struct.unpack("<I",mem(addr,4))[0]
                    def log():
                        addr,n=u32(BI+0x6c),u32(BI+0x70)
                        return mem(addr,n) if 0x4000000<=addr<0x4400000 and 0<n<8192 else b""
                    def wait(check):
                        end=time.monotonic()+90
                        while time.monotonic()<end:
                            if check():return
                            if u32(BI+0x50)&0x80000000:break
                            time.sleep(.25)
                        raise RuntimeError((hex(u32(BI+0x50)),log()))
                    def key(k):
                        command(q,"send-key",{"keys":[{"type":"qcode","data":k}],"hold-time":100})
                        time.sleep(.35)
                    time.sleep(6)
                    key("ret");key("ret")
                    wait(lambda:u32(BI+0x50)==5 and b"Lair:/" in log())
                    assert b"QEMU DISK HBFS READY" in log(),log()
                    def shell(text,needle):
                        old=len(log())
                        for c in text:key({" ":"spc",".":"dot","/":"slash"}.get(c,c))
                        key("ret");wait(lambda:needle in log()[old:] and log().endswith(b"> "))
                    if not second:
                        shell("mkdir lab",b"FILE OPERATION OK")
                        shell("cd lab",b"Lair:/lab>")
                        shell("write note persistent",b"FILE OPERATION OK")
                        shell("cat note",b"persistent")
                    else:
                        shell("cd lab",b"Lair:/lab>")
                        shell("cat note",b"persistent")
                    print("PASS: "+("fresh-boot persisted file" if second else "native HBFS create/write/read"),flush=True)
                    command(q,"quit")
        finally:
            if proc.poll() is None:proc.terminate()
            proc.wait(timeout=10)

def main():
    repo=Path(sys.argv[1]).resolve()
    catalog=Path(sys.argv[2]).resolve() if len(sys.argv)==3 else None
    if os.getenv('HBBOOT_COMBINED') and not catalog:raise ValueError('combined mode requires catalog')
    cap,start=CAP,START
    if catalog:
        cap=4194304
        rows=[dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=name)
              for kind,name,lo,hi in [(b.EFI,"EFI",40,69671),(b.RECOVERY,"Recovery",69672,888823),
                (b.HFS,"OSBoot",888824,2732015),(b.HFS,"Media",2732016,cap-34)]]
        entries=m.layout(rows,cap,catalog.stat().st_size)
        start=entries[4]["start"]
        assert start>=1048576 and start%2048==0 and entries[4]["end"]==start+COUNT-1
        assert catalog.read_bytes()[:8]==b"HBBOOT2\0"
    with tempfile.TemporaryDirectory(prefix="hbpd-") as t:
        w=Path(t);h=w/"hbfs.img";disk=w/"disk.img"
        m.build_hbfs(repo,h)
        with h.open("r+b") as f:f.write(b"HBANARCHY-QEMU" if catalog else b"HBPERSIST-QEMU")
        if not catalog: entries=[dict(type=str(m.HBFS_TYPE),id=str(uuid.uuid4()),name="Mellivora HBFS",
                     start=START,end=START+COUNT-1,flags=0)]
        table=b.table_for(entries);uid=uuid.uuid4()
        with disk.open("xb") as f,h.open("rb") as src:
            f.truncate(cap*512);f.seek(512);f.write(b.make_header(1,cap-1,2,cap,uid,table));f.write(table)
            if catalog:
                f.seek(entries[3]["start"]*512);f.write(catalog.read_bytes())
                for row in entries[:3]:
                    f.seek(row["start"]*512);f.write(("fixture:"+row["name"]).encode())
            f.seek(start*512)
            while data:=src.read(1024**2):
                if data!=bytes(len(data)):f.write(data)
                else:f.seek(len(data),1)
            f.seek((cap-33)*512);f.write(table);f.write(b.make_header(cap-1,1,cap-33,cap,uid,table))
        with disk.open("rb") as f:
            before=(b.digest(f,0,start*512),b.digest(f,(start+COUNT)*512,(cap-start-COUNT)*512))
        boot(w,disk,False);boot(w,disk,True)
        with disk.open("rb") as f,h.open("r+b") as out:
            assert before==(b.digest(f,0,start*512),b.digest(f,(start+COUNT)*512,(cap-start-COUNT)*512))
            f.seek(start*512);left=COUNT*512
            while left:
                data=f.read(min(left,1024**2));assert data;out.write(data);left-=len(data)
        subprocess.run([sys.executable,str(repo/"tools/fsck_hbfs.py"),str(h),"--strict"],check=True)
        print("PASS: unchanged non-HBFS sectors and strict fsck")
        if catalog: print("PASS: relocated HBFS alongside native payloads in multi-partition GPT")
if __name__=="__main__":main()
