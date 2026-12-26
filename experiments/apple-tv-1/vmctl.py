#!/usr/bin/env python3
"""Local-only QMP controller for the disposable Windows 2000 setup VM."""
import json, socket, sys, time, struct, zlib
from pathlib import Path

base=Path(__file__).resolve().parent  # copy this helper into the private workspace
qmp=base/"logs/atv-qmp.sock"
with socket.socket(socket.AF_UNIX) as s:
    s.settimeout(10)
    s.connect(str(qmp))
    f=s.makefile("rwb", buffering=0)
    def recv():
        while True:
            line=f.readline()
            if not line: raise RuntimeError("QMP disconnected")
            obj=json.loads(line)
            if "event" not in obj: return obj
    def cmd(name,args=None):
        data={"execute":name}
        if args is not None: data["arguments"]=args
        f.write((json.dumps(data)+"\n").encode())
        r=recv()
        if "error" in r: raise RuntimeError(r["error"])
        return r.get("return")
    recv(); cmd("qmp_capabilities")
    mode=sys.argv[1]
    if mode=="screen":
        out=base/"logs/screen.ppm"
        cmd("screendump",{"filename":str(out)})
        with out.open("rb") as fp:
            assert fp.readline().strip()==b"P6"
            dims=fp.readline()
            while dims.startswith(b"#"): dims=fp.readline()
            w,h=map(int,dims.split())
            assert fp.readline().strip()==b"255"
            rgb=fp.read()
        assert len(rgb)==w*h*3
        def chunk(t,d):
            return struct.pack(">I",len(d))+t+d+struct.pack(">I",zlib.crc32(t+d)&0xffffffff)
        png=b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0))
        png+=chunk(b"IDAT",zlib.compress(b"".join(b"\x00"+rgb[i:i+w*3] for i in range(0,len(rgb),w*3)),6))+chunk(b"IEND",b"")
        (base/"logs/screen.png").write_bytes(png)
        print("SCREEN",w,h)
    elif mode=="keys":
        for keys in sys.argv[2:]:
            if keys.startswith("sleep:"): time.sleep(float(keys[6:]));continue
            cmd("human-monitor-command",{"command-line":"sendkey "+keys+" 80"})
            time.sleep(.12)
    elif mode=="type":
        # For ordinary text only; never pass license keys or passwords on command lines.
        keymap={" ":"spc","-":"minus","\\":"backslash",":":"shift-semicolon",".":"dot","/":"slash","_":"shift-minus","@":"shift-2"}
        for char in sys.argv[2]:
            k=keymap.get(char,char)
            if len(char)==1 and char.isascii() and char.isupper(): k="shift-"+char.lower()
            cmd("human-monitor-command",{"command-line":"sendkey "+k+" 80"})
            time.sleep(.12)
    elif mode=="status":print(cmd("query-status"))
    elif mode=="powerdown":cmd("system_powerdown")
    elif mode=="quit":cmd("quit")
