#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Diskless synthetic firmware qualification; USB keyboard via real UHCI."""
import argparse
import json
from pathlib import Path
import socket
import subprocess
import tempfile
import time
from qemu_support import firmware, command, FB
from catalog_fixture import image as catalog_image

ROOT=Path(__file__).resolve().parent.parent
def run(qemu, image, mode, transport, owned=True, capture=None, ignored_storage=False):
    w,h=(1280,720) if mode=="720" else (640,480)
    length=(w+32)*h*4
    with tempfile.TemporaryDirectory(prefix="hb-boot-") as directory:
        work=Path(directory)
        firmware(work,(ROOT/"build"/image).read_bytes(),w,h,owned)
        cmd=[qemu,"-machine","pc,accel=tcg","-cpu","qemu32","-m","320",
             "-kernel",str(work/"smoke.elf"),"-display","none","-serial","none",
             "-monitor","none","-nic","none","-no-reboot","-no-shutdown",
             "-qmp",f"unix:{work/'qmp.sock'},server=on,wait=off"]
        if transport!="safe": cmd+=["-usb","-device","usb-kbd,id=kbd,port=1"]
        if transport in ("dual","dual-storage"): cmd+=["-device","usb-ehci,id=ehci"]
        sentinel=None
        if ignored_storage or transport.startswith("storage-") or transport=="dual-storage":
            sentinel=work/"catalog.img"
            original=catalog_image((ROOT/"build/mach_kernel").read_bytes(),"valid" if ignored_storage or transport=="dual-storage" else transport[8:])
            sentinel.write_bytes(original)
            cmd+=["-drive",f"if=none,id=probe,file={sentinel},format=raw,readonly=on",
                  "-device",("usb-storage,id=storage,drive=probe,bus=ehci.0,port=1" if transport=="dual-storage" else "usb-storage,id=storage,drive=probe,port=2")]
        with (work/"qemu.log").open("wb") as log:
            proc=subprocess.Popen(cmd,stdout=log,stderr=log)
            try:
                with socket.socket(socket.AF_UNIX) as client:
                    deadline=time.monotonic()+15
                    while True:
                        if proc.poll() is not None or time.monotonic()>deadline:
                            raise RuntimeError("QMP startup failed")
                        try:
                            client.connect(str(work/"qmp.sock"));break
                        except (FileNotFoundError,ConnectionRefusedError):time.sleep(.1)
                    client.settimeout(5)
                    with client.makefile("rwb",buffering=0) as stream:
                        assert "QMP" in json.loads(stream.readline())
                        command(stream,"qmp_capabilities")
                        def verify(page,expected_transport="dual" if transport=="dual-storage" else transport):
                            expected=work/"expected.raw"
                            actual=work/"actual.raw"
                            subprocess.run([str(ROOT/"build/test_menu"),mode,expected_transport,page,str(expected)],check=True)
                            goal=expected.read_bytes()
                            assert len(goal)==length
                            until=time.monotonic()+18
                            while time.monotonic()<until:
                                command(stream,"pmemsave",{"val":FB,"size":length,"filename":str(actual)})
                                if actual.read_bytes()==goal:
                                    print(f"PASS: {mode} {expected_transport} {page}: exact framebuffer including padding",flush=True)
                                    return goal
                                time.sleep(.15)
                            if transport in ("dual","dual-storage"):
                                import struct
                                for line in subprocess.check_output(["nm",str(ROOT/"build/ehci-qemu.elf")],text=True).splitlines():
                                    if line.endswith(" hb_ehci_stage"):
                                        addr=int(line.split()[0],16)
                                        command(stream,"pmemsave",{"val":addr,"size":4,"filename":str(work/"stage.raw")})
                                        print("EHCI_STAGE",struct.unpack("<I",(work/"stage.raw").read_bytes())[0])
                                print(command(stream,"human-monitor-command",{"command-line":"info pci"}))
                                print(command(stream,"human-monitor-command",{"command-line":"info registers"}))
                                for candidate in ("usb","no-controller","gate","safe"):
                                    subprocess.run([str(ROOT/"build/test_menu"),mode,candidate,page,str(expected)],check=True)
                                    if expected.read_bytes()==actual.read_bytes():print("ACTUAL_FRAME",candidate)
                            raise RuntimeError(f"frame mismatch {mode} {transport} {page}")
                        def key(name):
                            command(stream,"send-key",{"keys":[{"type":"qcode","data":name}],"hold-time":100})
                            time.sleep(.25)
                        frame=verify("menu")
                        if capture: capture.write_bytes(frame)
                        if transport=="dual-storage":
                            import struct
                            for line in subprocess.check_output(["nm",str(ROOT/"build/ehci-qemu.elf")],text=True).splitlines():
                                if line.endswith(" hb_ehci_described"):
                                    addr=int(line.split()[0],16)
                                    command(stream,"pmemsave",{"val":addr,"size":4,"filename":str(work/"desc.raw")})
                                    assert struct.unpack("<I",(work/"desc.raw").read_bytes())[0]==1,"EHCI control enumeration did not complete"
                                    print("PASS: high-speed USB device descriptors received through real emulated EHCI; storage unconfigured",flush=True)
                        if transport in ("usb","dual","dual-storage"):
                            key("down");verify("brassyn")
                            key("ret");verify("brassyn-details")
                            key("ret");verify("brassyn-details") # no handoff
                            key("esc");verify("brassyn")
                            key("esc");verify("diagnostics")
                            key("esc");verify("brassyn")
                        elif transport=="storage-valid":
                            key("ret");verify("mellivora-details")
                            key("esc");verify("menu")
                            key("down");verify("brassyn")
                            key("ret");verify("brassyn-details")
                            key("esc");verify("brassyn")
                            key("down");verify("menu")
                            key("up");verify("brassyn")
                            key("ret");verify("brassyn-details")
                            key("ret");verify("brassyn-details")
                            key("esc");verify("brassyn")
                            command(stream,"device_del",{"id":"storage"})
                            verify("brassyn","usb")
            finally:
                if proc.poll() is None:proc.terminate()
                try:proc.wait(timeout=3)
                except subprocess.TimeoutExpired:proc.kill();proc.wait()
        if sentinel:
            assert sentinel.read_bytes()==original, "read-only disk changed"
            print("PASS: USB fixture unchanged byte-for-byte",flush=True)
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--qemu",default="qemu-system-i386")
    p.add_argument("--capture",type=Path)
    args=p.parse_args()
    run(args.qemu,"mach_kernel","720","safe",capture=args.capture)
    run(args.qemu,"mach_kernel.input","480","no-controller")
    run(args.qemu,"mach_kernel.usb-qemu","480","gate",owned=False)
    run(args.qemu,"mach_kernel.usb-qemu","480","usb",ignored_storage=True)
    run(args.qemu,"mach_kernel.storage-qemu","480","storage-valid")
    run(args.qemu,"mach_kernel.storage-qemu","480","storage-bad")
    run(args.qemu,"mach_kernel.storage-qemu","480","storage-foreign")
if __name__=="__main__":main()
