#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Launch the diskless Honey Badger Computer Apple TV menu emulator."""
import argparse
import json
from pathlib import Path
import socket
import struct
import subprocess
import sys
import tempfile
import time
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "test"))
from qemu_support import FB, command, firmware

WIDTH, HEIGHT = 640, 480
STRIDE = (WIDTH + 32) * 4


def screenshot(q, work, output):
    raw = work / "frame.raw"
    command(q, "pmemsave", {"val": FB, "size": STRIDE * HEIGHT,
                           "filename": str(raw)})
    data = raw.read_bytes()
    if len(data) != STRIDE * HEIGHT:
        raise RuntimeError("unexpected framebuffer size")
    rows = []
    for y in range(HEIGHT):
        row = data[y * STRIDE:y * STRIDE + WIDTH * 4]
        rgb = bytearray(WIDTH * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = row[2::4], row[1::4], row[0::4]
        rows.append(b"\0" + rgb)
    def chunk(tag, payload):
        return (struct.pack(">I", len(payload)) + tag + payload +
                struct.pack(">I", zlib.crc32(tag + payload) & 0xffffffff))
    output.write_bytes(b"\x89PNG\r\n\x1a\n" +
                       chunk(b"IHDR", struct.pack(">2I5B", WIDTH, HEIGHT, 8, 2, 0, 0, 0)) +
                       chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b""))
    print("Frame:", output, flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--qemu", default="qemu-system-i386")
    parser.add_argument("--frame", type=Path, default=Path("build/emulator-menu.png"))
    parser.add_argument("--snapshot", action="store_true", help="capture boot menu and exit")
    args = parser.parse_args()
    output = args.frame.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["make", "build/mach_kernel.usb-qemu"], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(prefix="hbc-emulator-") as directory:
        work = Path(directory)
        firmware(work, (ROOT / "build/mach_kernel.usb-qemu").read_bytes(), WIDTH, HEIGHT)
        cmd = [args.qemu, "-machine", "pc,accel=tcg", "-cpu", "qemu32", "-m", "320",
               "-kernel", str(work / "smoke.elf"), "-display", "none", "-serial", "none",
               "-monitor", "none", "-nic", "none", "-no-reboot", "-no-shutdown",
               "-usb", "-device", "usb-hub,id=hub,port=1",
               "-device", "usb-kbd,id=kbd,usb_version=1,port=1.1",
               "-device", "usb-mouse,id=mouse,usb_version=1,port=1.2",
               "-qmp", f"unix:{work/'qmp.sock'},server=on,wait=off"]
        proc = subprocess.Popen(cmd)
        try:
            with socket.socket(socket.AF_UNIX) as client:
                limit = time.monotonic() + 15
                while True:
                    try:
                        client.connect(str(work / "qmp.sock"))
                        break
                    except (FileNotFoundError, ConnectionRefusedError):
                        if proc.poll() is not None or time.monotonic() >= limit:
                            raise RuntimeError("QEMU did not start")
                        time.sleep(.1)
                client.settimeout(5)
                with client.makefile("rwb", buffering=0) as q:
                    if "QMP" not in json.loads(q.readline()):
                        raise RuntimeError("invalid QMP greeting")
                    command(q, "qmp_capabilities")
                    time.sleep(3)
                    screenshot(q, work, output)
                    if args.snapshot:
                        return
                    print("Commands: up, down, left, right, enter, escape, move X Y, click, frame, quit")
                    while True:
                        try:
                            parts = input("hbc> ").lower().split()
                        except EOFError:
                            break
                        if not parts:
                            continue
                        op = parts[0]
                        if op == "quit":
                            break
                        if op in ("up", "down", "left", "right", "enter", "escape"):
                            command(q, "send-key", {"keys": [{"type": "qcode",
                                "data": {"enter":"ret", "escape":"esc"}.get(op, op)}],
                                "hold-time":100})
                        elif op == "move" and len(parts) == 3:
                            try:
                                dx, dy = (int(v) for v in parts[1:])
                                if not (-127 <= dx <= 127 and -127 <= dy <= 127):
                                    raise ValueError()
                            except ValueError:
                                print("Use two relative integer counts from -127 to 127.")
                                continue
                            command(q, "input-send-event", {"events":[
                                {"type":"rel","data":{"axis":"x","value":dx}},
                                {"type":"rel","data":{"axis":"y","value":dy}}]})
                        elif op == "click":
                            for down in (True, False):
                                command(q, "input-send-event", {"events":[
                                    {"type":"btn","data":{"button":"left","down":down}}]})
                                time.sleep(.15)
                        elif op != "frame":
                            print("Unknown command.")
                            continue
                        time.sleep(.3)
                        screenshot(q, work, output)
        finally:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()


if __name__ == "__main__":
    main()
