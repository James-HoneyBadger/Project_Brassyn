#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Diskless resident G3 integration test: full kernel + live archive."""
import os, json, socket, struct, subprocess, tempfile, time
from pathlib import Path
from qemu_support import firmware, command, FB
ROOT=Path(__file__).resolve().parent.parent
BI=0x046f0000
W,H=map(int,os.environ.get("G3_SIZE","1280x720").split("x"))
S=4 if W>=1600 and H>=900 else 3 if W>=1000 and H>=600 else 2
COLS=(W-32)//(6*S); ROWS=(H-32)//(8*S); PITCH=(W+32)*4
FG=b"\xf1\xf4\xe7\x00"; BG=b"\x29\x1d\x10\x00"
with tempfile.TemporaryDirectory(prefix="hb-g3-") as directory:
    w=Path(directory)
    firmware(w,(ROOT/"build/mach_kernel.resident-qemu").read_bytes(),W,H,resident=True)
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
                    for text,needle in [("help",b"HELP MEM LS PWD"),("mem",b"FREE PAGES"),("ls",b"boot"),("install",b"COMMAND NOT AVAILABLE")]:
                        old=len(transcript())
                        for c in text:key(c)
                        key("ret");wait(lambda:needle in transcript()[old:],"resident USB keyboard "+text)
                    def pixels():return mem(FB,PITCH*H)
                    def row_has_ink(raw,row):
                        top=24+row*8*S
                        return any(FG in raw[y*PITCH+64:y*PITCH+64+COLS*6*S*4] for y in range(top,top+8*S))
                    raw=pixels();assert row_has_ink(raw,0)
                    assert b"Honey Badger Universe | Apple TV 1" in transcript()
                    # Enter enough lines to scroll, then prove pixels are present at the bottom.
                    for _ in range(ROWS+2):key("ret")
                    raw=pixels();assert row_has_ink(raw,ROWS-1)
                    assert all(raw[y*PITCH:y*PITCH+W*4]==b"\x00\xa0\x00\x00"*W for y in range(8))
                    assert all(raw[y*PITCH+W*4:(y+1)*PITCH]==bytes(128) for y in range(H))
                    print(f"PASS: {W}x{H} viewport {COLS}x{ROWS}, bottom-row scrolling, marker and pitch padding retained")
                    # Clear through the keyboard and verify old bottom rows are erased.
                    for c in "clear":key(c)
                    key("ret");time.sleep(.5)
                    raw=pixels();assert row_has_ink(raw,0) and not row_has_ink(raw,ROWS-1)
                    print("PASS: clear resets screen and cursor")
                    print(transcript().decode("ascii",errors="replace"))
                    print("PASS: actual framebuffer and live keyboard callback, no disks attached")
        finally:
            proc.terminate()
            try:proc.wait(timeout=5)
            except subprocess.TimeoutExpired:proc.kill();proc.wait()
