#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Diskless resident G3 integration test: full kernel + live archive."""
import json, socket, struct, subprocess, tempfile, time
from pathlib import Path
from qemu_support import firmware, command, FB
ROOT=Path(__file__).resolve().parent.parent
BI=0x046f0000
with tempfile.TemporaryDirectory(prefix="hb-g3-") as directory:
    w=Path(directory)
    firmware(w,(ROOT/"build/mach_kernel.resident-qemu").read_bytes(),1280,720,resident=True)
    cmd=["qemu-system-i386","-machine","pc,accel=tcg","-cpu","qemu32","-m","320",
         "-kernel",str(w/"smoke.elf"),"-display","none","-serial","none","-monitor","none",
         "-nic","none","-no-reboot","-no-shutdown","-usb","-device","usb-kbd,id=kbd,port=1",
         "-qmp",f"unix:{w/'qmp.sock'},server=on,wait=off"]
    with (w/"qemu.log").open("wb") as log:
        proc=subprocess.Popen(cmd,stdout=log,stderr=log)
        try:
            with socket.socket(socket.AF_UNIX) as sock:
                sock.settimeout(5);end=time.monotonic()+20
                while True:
                    try:sock.connect(str(w/"qmp.sock"));break
                    except (FileNotFoundError,ConnectionRefusedError):
                        if time.monotonic()>end:raise
                        time.sleep(.1)
                with sock.makefile("rwb",buffering=0) as q:
                    assert "QMP" in json.loads(q.readline());command(q,"qmp_capabilities")
                    def mem(addr,size):
                        p=w/"readback.raw";command(q,"pmemsave",{"val":addr,"size":size,"filename":str(p)})
                        return p.read_bytes()
                    def u32(addr):return struct.unpack("<I",mem(addr,4))[0]
                    def key(k):
                        command(q,"send-key",{"keys":[{"type":"qcode","data":k}],"hold-time":80});time.sleep(.3)
                    def transcript():
                        addr,n=u32(BI+0x6c),u32(BI+0x70)
                        return mem(addr,n) if 0x04000000<=addr<0x04400000 and 0<n<8192 else b""
                    def wait(check,label,seconds=60):
                        end=time.monotonic()+seconds
                        while time.monotonic()<end:
                            if check():print("PASS:",label,flush=True);return
                            if u32(BI+0x50)&0x80000000:break
                            time.sleep(.25)
                        print("phase",hex(u32(BI+0x50)),"ack",hex(u32(BI+0x44)),
                              "log",transcript(),command(q,"human-monitor-command",{"command-line":"info registers"}),flush=True)
                        raise RuntimeError(label)
                    time.sleep(5)
                    key("ret");key("ret")
                    wait(lambda:u32(BI+0x50)==5 and b"Lair:/" in transcript(),"native G3 guarded RAM runtime",150)
                    assert u32(BI+0x44)==0x4b4f3156
                    assert u32(BI+0x58)&1
                    def shell(text,needle):
                        old=len(transcript())
                        for c in text:key({" ":"spc",".":"dot","/":"slash","-":"minus"}.get(c,c))
                        key("ret")
                        wait(lambda:needle in transcript()[old:] and transcript().endswith(b"> "),"shell "+text)
                        return transcript()[old:]
                    shell("help",b"MKDIR name")
                    shell("sysinfo",b"HDMI: 1280x720")
                    shell("mem",b"FREE PAGES")
                    shell("df",b"HBFS RAM volume: 32 MiB")
                    shell("mkdir lab",b"RAM FILE OPERATION OK")
                    shell("cd lab",b"Lair:/lab> ")
                    shell("pwd",b"/lab")
                    shell("touch empty",b"RAM FILE OPERATION OK")
                    shell("stat empty",b"Size: 0 bytes")
                    shell("write note hello honey badger",b"RAM FILE OPERATION OK")
                    shell("stat note",b"Size: 19 bytes")
                    out=shell("cat note",b"hello honey badger")
                    assert out.count(b"hello honey badger")==1
                    shell("cp note copy",b"RAM FILE OPERATION OK")
                    shell("cat copy",b"hello honey badger")
                    shell("write note overwrite",b"NAME ALREADY EXISTS")
                    shell("cat note",b"hello honey badger")
                    shell("rm copy",b"RAM FILE OPERATION OK")
                    shell("cat copy",b"RAM FILE OPERATION FAILED")
                    shell("touch ../bad",b"Use a local name")
                    shell("cd /",b"Lair:/> ")
                    shell("rm lab",b"RAM FILE OPERATION FAILED")
                    shell("install",b"COMMAND NOT AVAILABLE")
                    shell("run",b"COMMAND NOT AVAILABLE")
                    shell("df",b"Free: ")
                    assert b"\xf1\xf4\xe7\x00" in mem(FB,1312*720*4)
                    print(transcript().decode("ascii",errors="replace"))
                    print("PASS: actual framebuffer and live keyboard callback, no disks attached")
        finally:
            proc.terminate()
            try:proc.wait(timeout=5)
            except subprocess.TimeoutExpired:proc.kill();proc.wait()
