#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read-only USB -> complete digest -> relocated native entry, in QEMU only."""
import argparse
import json
from pathlib import Path
import socket
import struct
import re
import subprocess
import tempfile
import time
from qemu_support import firmware, command, FB
from payload_fixture import archive,image,ntatv_fixture
ROOT=Path(__file__).resolve().parents[1]
PAGES={0:"mellivora-details",3:"brassyn-details"}

class Debugger:
    """Minimal RSP client: hardware breakpoint, no target byte modification."""
    def __init__(self,path):
        self.sock=socket.socket(socket.AF_UNIX)
        self.sock.settimeout(90)
        self.sock.connect(str(path))
    def receive(self):
        while True:
            b=self.sock.recv(1)
            if not b:raise RuntimeError("GDB disconnected")
            if b==b"$":break
        buf=bytearray()
        while True:
            b=self.sock.recv(1)
            if not b:raise RuntimeError("GDB disconnected")
            if b==b"#":break
            buf.extend(b)
        checksum=self.sock.recv(1)+self.sock.recv(1)
        assert len(checksum)==2 and int(checksum,16)==sum(buf)%256
        self.sock.sendall(b"+")
        return bytes(buf)
    def send(self,msg,reply=True):
        data=msg.encode()
        self.sock.sendall(b"$"+data+b"#"+f"{sum(data)%256:02x}".encode())
        assert self.sock.recv(1)==b"+"
        return self.receive() if reply else None
    def close(self):self.sock.close()

def run(qemu,primary,aux,target,scenario,expected_frame=None,basic_log=None,nt_startup=False,nt_disk=None,internal=False,nt_overlay=False):
    if target not in PAGES:
        raise ValueError("only Mellivora and Brassyn are boot menu targets")
    if nt_overlay and (nt_disk is None or not internal):
        raise ValueError("internal overlay requires a synthetic disk probe")
    if nt_disk is not None:
        if not nt_startup or not nt_disk.is_file() or "," in str(nt_disk):
            raise ValueError("disk probe requires a regular-file synthetic image and pinned startup")
        nt_disk = nt_disk.resolve(strict=True)
        if "," in str(nt_disk):
            raise ValueError("invalid disk image path")
        if nt_overlay:
            meta=json.loads(subprocess.check_output(["qemu-img","info","--output=json",str(nt_disk)]))
            if meta.get("format")!="qcow2" or meta.get("virtual-size")!=160041885696 or meta.get("backing-filename-format")!="raw":
                raise ValueError("expected private qcow2 overlay on a synthetic raw hybrid fixture")
            backing_path=Path(meta["full-backing-filename"])
            if backing_path.is_symlink():raise ValueError("symlink backing rejected")
            backing=backing_path.resolve(strict=True)
            if not backing.is_file() or backing.stat().st_size!=160041885696:
                raise ValueError("backing must be a full-size regular fixture")
            if backing==nt_disk:
                raise ValueError("invalid backing")
            # Never use raw devices; the emulator-only guest also requires
            # the explicit sector-34 test marker before enabling its ATA menu.

    if nt_startup:
        import hashlib
        if target!=3 or hashlib.sha256(primary).hexdigest()!="3bcf921e284cd7419768319f5ff1d7461cabbf902b3d586c17fa76d23ff64b36":
            raise ValueError("startup probe is pinned to the inspected NTATV 1.1 artifact")
    manager=(ROOT/("build/mach_kernel.internal-menu-qemu" if internal else "build/mach_kernel.handoff-qemu")).read_bytes()
    with tempfile.TemporaryDirectory(prefix="hb-handoff-") as folder:
        work=Path(folder)
        firmware(work,manager,640,480)
        media=work/"payload.img"
        original=image([(target+1,primary,aux)],"late-corrupt" if scenario=="digest-bad" else "valid")
        media.write_bytes(original)
        if internal and not nt_overlay:
            import sys,uuid
            sys.path.insert(0,str(ROOT/"tools"))
            import install_image as b
            import multiboot_stage as m
            cap=4194304
            rows=[dict(type=str(kind),id=str(uuid.uuid4()),start=lo,end=hi,flags=0,name=name)
                  for kind,name,lo,hi in [(b.EFI,"EFI",40,69671),(b.RECOVERY,"Recovery",69672,888823),
                  (b.HFS,"OSBoot",888824,2732015),(b.HFS,"Media",2732016,cap-34)]]
            entries=m.layout(rows,cap,len(original));table=b.table_for(entries);uid=uuid.uuid4()
            with media.open("wb") as f:
                f.truncate(cap*512);f.seek(510);f.write(bytes((0x55,0xaa)))
                f.write(b.make_header(1,cap-1,2,cap,uid,table));f.write(table)
                f.seek(entries[3]["start"]*512);f.write(original)
                f.seek((cap-33)*512);f.write(table);f.write(b.make_header(cap-1,1,cap-33,cap,uid,table))
            with media.open("rb") as f: disk_digest=b.digest(f,0,cap*512)
            assert nt_disk is None
        cmd=[qemu,"-machine","pc,accel=tcg","-cpu","qemu32","-m","320",
             "-kernel",str(work/"smoke.elf"),"-display","none","-serial","none","-monitor","none",
             "-nic","none","-no-reboot","-no-shutdown","-usb","-device","usb-kbd,id=kbd,port=1",
             "-drive",f"if=none,id=probe,file={media},format=raw,readonly=on",
             "-device","usb-storage,id=storage,drive=probe,port=2",
             "-qmp",f"unix:{work/'qmp.sock'},server=on,wait=off"]
        if internal:
            idx=cmd.index("-drive")
            del cmd[idx:idx+4]
            if not nt_overlay:cmd += ["-drive",f"file={media},format=raw,if=ide,index=0,snapshot=on"]
        if nt_disk is not None:
            cmd += ["-drive", f"file={nt_disk},format={'qcow2' if nt_overlay else 'raw'},if=ide,index=0"+("" if nt_overlay else ",snapshot=on")]
        debug=target==3 and scenario not in ("digest-bad","archive-mismatch","format-bad")
        if debug:cmd+=["-S","-gdb",f"unix:{work/'gdb.sock'},server=on,wait=off"]
        debugger=None
        with (work/"qemu.log").open("wb") as log:
            proc=subprocess.Popen(cmd,stdout=log,stderr=log)
            try:
                with socket.socket(socket.AF_UNIX) as client:
                    deadline=time.monotonic()+15
                    while True:
                        if proc.poll() is not None or time.monotonic()>deadline:
                            raise RuntimeError("QMP startup failed")
                        try:client.connect(str(work/"qmp.sock"));break
                        except (FileNotFoundError,ConnectionRefusedError):time.sleep(.1)
                    client.settimeout(5)
                    with client.makefile("rwb",buffering=0) as stream:
                        assert "QMP" in json.loads(stream.readline())
                        command(stream,"qmp_capabilities")
                        if debug:
                            # Synthetic firmware starts paused. Arm the exact mapped
                            # entry before running; never execute real FreeLoader.
                            debugger=Debugger(work/"gdb.sock")
                            entry=struct.unpack_from("<I",primary,84+56)[0]
                            assert debugger.send("?").startswith((b"S",b"T"))
                            assert debugger.send(f"Z1,{entry:x},1")==b"OK"
                            debugger.send("c",False)
                        def memory(addr,n):
                            path=work/"readback.raw"
                            command(stream,"pmemsave",{"val":addr,"size":n,"filename":str(path)})
                            return path.read_bytes()
                        def wait_for(check,label):
                            deadline=time.monotonic()+120
                            while time.monotonic()<deadline:
                                if check():
                                    print(f"PASS: {scenario}, {label}",flush=True);return
                                time.sleep(.15)
                            raise RuntimeError(f"failed: {scenario}, {label}")
                        def frame(mode,page):
                            if internal: mode=mode.replace("handoff-","internal-")
                            ref=work/"expected.raw"
                            subprocess.run([str(ROOT/"build/test_menu"),"480",mode,page,str(ref)],check=True)
                            goal=ref.read_bytes()
                            wait_for(lambda:memory(FB,len(goal))==goal,mode+" "+page)
                        def key(name):
                            command(stream,"send-key",{"keys":[{"type":"qcode","data":name}],"hold-time":100})
                            time.sleep(.3)
                        frame("handoff-available","menu")
                        if target==3:key("down")
                        key("ret");frame("handoff-available",PAGES[target])
                        assert memory(0x100000,4096)==manager[:4096] # first press never launches
                        key("ret")
                        if scenario in ("digest-bad","archive-mismatch","format-bad"):
                            frame("handoff-failed",PAGES[target])
                            assert memory(0x100000,4096)==manager[:4096]
                        elif target==3:
                            assert debugger.receive().startswith((b"S05",b"T05"))
                            registers=command(stream,"human-monitor-command",{"command-line":"info registers"})
                            assert re.search(r"EIP="+f"{entry:08x}",registers,re.I),registers
                            assert re.search(r"EAX=0f001000",registers,re.I),registers
                            addr,mem,off,n=struct.unpack_from("<4I",primary,52)
                            assert memory(addr,n)==primary[off:off+n]
                            assert memory(addr+n,mem-n)==bytes(mem-n)
                            assert memory(0x0f001000+1076,8)==struct.pack("<II",addr,mem)
                            print(f"PASS: {scenario}, exact mapped PE, zero-fill, EAX bootargs and hardware breakpoint at {entry:#x}",flush=True)
                            if nt_startup:
                                assert entry==0x110204
                                assert debugger.send(f"z1,{entry:x},1")==b"OK"
                                assert debugger.send("Z1,110288,1")==b"OK"
                                debugger.send("c",False)
                                assert debugger.receive().startswith((b"S05",b"T05"))
                                registers=command(stream,"human-monitor-command",{"command-line":"info registers"})
                                assert re.search(r"EIP=00110288",registers,re.I),registers
                                assert memory(0x110200,4)==struct.pack("<I",0x0f001000)
                                print("PASS: actual FreeLoader startup reached C entry",flush=True)
                                if nt_disk is not None:
                                    assert debugger.send("z1,110288,1")==b"OK"
                                    for point in (0x1102af,0x12909a):
                                        assert debugger.send(f"Z1,{point:x},1")==b"OK"
                                    debugger.send("c",False)
                                    debugger.sock.settimeout(180 if nt_overlay else 45)
                                    try:
                                        stop=debugger.receive()
                                        regs=command(stream,"human-monitor-command",{"command-line":"info registers"})
                                        if re.search(r"EIP=001102af",regs,re.I):
                                            print("PASS: FreeLoader machine-init call returned",flush=True)
                                            assert debugger.send("z1,1102af,1")==b"OK"
                                            debugger.send("c",False)
                                            stop=debugger.receive()
                                            regs=command(stream,"human-monitor-command",{"command-line":"info registers"})
                                        print("loader stop",stop,regs,flush=True)
                                        print(command(stream,"query-status"),flush=True)
                                        if re.search(r"EIP=0012909a",regs,re.I):
                                            esp=int(re.search(r"ESP=([0-9a-f]+)",regs,re.I)[1],16)
                                            print("exception vector",memory(0x129020,4).hex(),
                                                  "stack",memory(esp,256).hex(),flush=True)
                                    except TimeoutError:
                                        command(stream,"stop")
                                        print("loader diagnostic deadline reached",flush=True)
                                        print(command(stream,"human-monitor-command",{"command-line":"info registers"}),flush=True)
                                    # Capture actual VGA output as well as the synthetic EFI
                                    # framebuffer. NT may switch display drivers.
                                    import os
                                    if os.environ.get("HBBOOT_NTATV_FRAME"):
                                        command(stream,"screendump",{"filename":str(work/"loader.ppm")})
                                        with open(os.environ["HBBOOT_NTATV_FRAME"],"xb") as f:
                                            f.write((work/"loader.ppm").read_bytes())
                                    for item in command(stream,"query-blockstats"):
                                        print(item.get("device"),"reads",item["stats"]["rd_operations"],
                                              "bytes",item["stats"]["rd_bytes"],flush=True)
                                    print("DIAGNOSTIC ONLY: Windows startup is not qualified",flush=True)


                        elif target==2 and basic_log is not None:
                            def transcript():
                                return memory(basic_log,8192).split(b"\0",1)[0]
                            wait_for(lambda:b"14047 BYTES FREE" in transcript() and b"OK" in transcript(),
                                     "actual HB BASIC startup")
                            start=transcript()
                            for ch in "print 2":key("spc" if ch==" " else ch)
                            key("ret")
                            wait_for(lambda:b"\r\n 2 \r\n" in transcript()[len(start):],
                                     "actual BASIC PRINT result")
                        elif target==2:
                            wait_for(lambda:memory(FB,4)==struct.pack("<I",0x00424153),
                                     "BASIC ABI fixture entry and DMA-off marker")
                            assert memory(0x100000,len(primary))==primary
                        elif target==0:
                            wait_for(lambda:memory(0x7f0044,4)==struct.pack("<I",0x4b4f3156),
                                     "guarded Mellivora ABI acknowledgement")
                            if scenario=="actual-full-mellivora":
                                def u32(addr):return struct.unpack("<I",memory(addr,4))[0]
                                def transcript():
                                    addr,n=u32(0x7f006c),u32(0x7f0070)
                                    return memory(addr,n) if 0x100000<=addr<0x500000 and 0<n<=8192 else b""
                                wait_for(lambda:u32(0x7f0050)==5 and b"Lair:/" in transcript(),"actual Mellivora runtime prompt")
                                assert u32(0x7f0058)&1
                                assert u32(0x7f0068)!=0
                                before=transcript()
                                for ch in "help":key(ch)
                                key("ret")
                                wait_for(lambda:b"HELP MEM LS PWD" in transcript()[len(before):],"actual Mellivora HELP command")
                                print(transcript()[-1024:],flush=True)
                            else:
                                assert memory(0x100000,len(primary))==primary
                                assert memory(0x800000,len(aux))==aux
                                assert memory(FB,4)==struct.pack("<I",0xa000)
                        elif expected_frame is not None:
                            wait_for(lambda:memory(FB,len(expected_frame))==expected_frame,
                                     "actual Vega desktop exact framebuffer")
                            assert memory(0x100000,4096)==primary[:4096]
                            assert memory(0x0f001000+1080,4)==struct.pack("<I",len(primary))
                        else:
                            wait_for(lambda:memory(FB,4)==struct.pack("<I",0x0056e6a1),
                                     "native Mach-O entry and DMA-off marker")
                            assert memory(0x100000,len(primary))==primary
            finally:
                if proc.poll() is None:proc.terminate()
                try:proc.wait(timeout=3)
                except subprocess.TimeoutExpired:proc.kill();proc.wait()
                if debugger:debugger.close()
        if internal and not nt_overlay:
            with media.open("rb") as f: assert b.digest(f,0,cap*512)==disk_digest
        else: assert media.read_bytes()==original
        print("PASS: unused payload fixture unchanged; writes confined to private overlay" if nt_overlay else "PASS: read-only fixture unchanged",flush=True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--qemu",default="qemu-system-i386")
    p.add_argument("--mellivora-kernel",type=Path)
    p.add_argument("--mellivora-archive",type=Path)
    p.add_argument("--ntatv",type=Path)
    p.add_argument("--ntatv-startup",action="store_true")
    p.add_argument("--ntatv-disk-probe",type=Path,help="synthetic regular-file image only; snapshot overlay")
    p.add_argument("--internal-overlay",action="store_true",help="opt-in private marked qcow2 fixture; guest changes persist only in overlay")
    p.add_argument("--actual-only",action="store_true")
    a=p.parse_args()
    if not a.actual_only:
        v=(ROOT/"build/native-fixture.macho").read_bytes()
        k=(ROOT/"build/mellivora-fixture.bin").read_bytes()
        run(a.qemu,k,archive(k),0,"guarded-fixture")
        run(a.qemu,k,archive(k+b"X"),0,"archive-mismatch")
        run(a.qemu,ntatv_fixture(),None,3,"ntatv-fixture")
        run(a.qemu,ntatv_fixture(),None,3,"digest-bad")
        run(a.qemu,v,None,3,"format-bad")
    if bool(a.mellivora_kernel)!=bool(a.mellivora_archive):
        p.error("provide both Mellivora kernel and matching archive")
    if a.mellivora_kernel:
        run(a.qemu,a.mellivora_kernel.read_bytes(),a.mellivora_archive.read_bytes(),0,"actual-full-mellivora")
    if a.internal_overlay and not a.ntatv_disk_probe:
        p.error("internal overlay requires disk probe")
    if a.ntatv_disk_probe and not (a.ntatv_startup and a.ntatv and a.actual_only):
        p.error("disk probe requires --actual-only --ntatv-startup --ntatv")
    if a.ntatv_startup and not a.ntatv:
        p.error("--ntatv-startup requires --ntatv")
    if a.ntatv:
        run(a.qemu,a.ntatv.read_bytes(),None,3,"actual-ntatv",nt_startup=a.ntatv_startup,nt_disk=a.ntatv_disk_probe,internal=a.internal_overlay,nt_overlay=a.internal_overlay)
    if a.actual_only and not (a.mellivora_kernel or a.ntatv):
        p.error("provide at least one actual payload")
if __name__=="__main__":main()
