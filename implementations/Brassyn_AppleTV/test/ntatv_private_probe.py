#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Opt-in Apple TV 1 shared-hub USB replay with privately supplied boot media.

Requires QEMU, qemu-img and a 32-bit assembler/linker. Never use a device
node or a live disk. All captures stay in a private temporary directory.
The Windows input frames require visual review; menu failure exits 1.
"""
import argparse
import json
import os
import re
from pathlib import Path
import socket
import subprocess
import tempfile
import time
import statistics

from qemu_support import firmware, command
from ntatv_menu_navigation import check, selection


def check_shared_hub(info):
    """Require the keyboard and mouse to share one hub and one USB bus."""
    devices = {}
    for line in info.splitlines():
        match = re.search(r"Device (\d+)\.\d+, Port ([\d.]+), .*?Product (.*?)(?:, ID: (\w+))?$", line.strip())
        if match:
            bus, port, product, device_id = match.groups()
            if device_id in ("hub", "kbd", "mouse"):
                if device_id in devices:
                    raise ValueError("duplicate USB fixture device")
                devices[device_id] = (bus, port, product)
    expected = {"hub": ("1", "QEMU USB Hub"),
                "kbd": ("1.1", "QEMU USB Keyboard"),
                "mouse": ("1.2", "QEMU USB Mouse")}
    if set(devices) != set(expected):
        raise ValueError("both HID devices and their shared hub must be present")
    if len({value[0] for value in devices.values()}) != 1:
        raise ValueError("USB devices do not share the controller bus")
    for device_id, (port, product) in expected.items():
        if devices[device_id][1:] != (port, product):
            raise ValueError("unexpected USB device or port: " + device_id)


def disk_format(path):
    if not path.is_file() or ',' in str(path):
        raise ValueError("use a private regular image file")
    chain = json.loads(subprocess.check_output(
        ["qemu-img", "info", "--backing-chain", "--output=json", str(path)]))
    for item in chain:
        if item["format"] not in ("raw", "qcow2"):
            raise ValueError("unsupported image format")
        if not Path(item["filename"]).is_file():
            raise ValueError("all backing files must be regular local files")
    return chain[0]["format"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("loader", type=Path)
    parser.add_argument("disk", type=Path)
    parser.add_argument("--mode", choices=("navigation", "timeout"), default="navigation")
    parser.add_argument("--expect-console", action="store_true", help="require KQABCD handoff markers")
    parser.add_argument("--typing", action="store_true", help="exercise Notepad typing interleaved with mouse movement")
    parser.add_argument("--latency", action="store_true", help="capture synthetic shared-hub HID timings and exercise rapid typing; implies --typing")
    parser.add_argument("--motion", action="store_true", help="capture settled cursor positions after alternating relative motion; implies --latency")
    parser.add_argument("--shutdown", action="store_true", help="exercise normal keyboard shutdown; implies --typing")
    parser.add_argument("--mouse-trajectory", action="store_true", help="measure horizontal and vertical cursor displacement on a plain desktop; implies --latency")
    parser.add_argument("--expect-linear", action="store_true", help="require one cursor pixel per injected relative unit; implies --mouse-trajectory")
    parser.add_argument("--expect-companion", action="store_true", help="require exact emulator companion-release markers KQABCDJR")
    args = parser.parse_args()
    if args.expect_linear:
        args.mouse_trajectory = True
    if args.motion and args.mouse_trajectory:
        parser.error("choose one cursor measurement mode")
    if args.mouse_trajectory:
        args.latency = True
    if args.motion:
        args.latency = True
    if args.shutdown:
        args.typing = True
    if args.latency:
        args.typing = True
    disk = args.disk.resolve()
    fmt = disk_format(disk)
    if not args.loader.is_file():
        parser.error("loader must be a private regular file")
    os.umask(0o077)
    work = Path(tempfile.mkdtemp(prefix="hb-atv1-"))
    print("Private captures:", work, flush=True)
    firmware(work, args.loader.read_bytes(), 1280, 720, resident=True, atv=True)
    cpu = "pentium3,family=6,model=13,stepping=8,+sse2,+clflush,+nx,+pae,+apic"
    argv = ["qemu-system-i386", "-machine", "pc,accel=tcg,i8042=off",
            "-smp", "1", "-cpu", cpu, "-m", "264", "-nic", "none",
            "-usb", "-device", "usb-hub,id=hub,port=1", "-device",
            "usb-kbd,id=kbd,usb_version=1,port=1.1" + (",pcap=kbd.pcap" if args.latency else ""), "-device",
            "usb-mouse,id=mouse,usb_version=1,port=1.2" + (",pcap=mouse.pcap" if args.latency else ""), "-device",
            "usb-ehci,id=ehci", "-display", "none", "-drive",
            f"file={disk},format={fmt},if=ide,index=0,snapshot=on",
            "-debugcon", "file:stages", "-no-reboot", "-no-shutdown",
            "-kernel", "smoke.elf", "-qmp", "unix:q,server=on,wait=off"]
    p = subprocess.Popen(argv, cwd=work)
    try:
        time.sleep(5)
        with socket.socket(socket.AF_UNIX) as s:
            s.settimeout(10)
            s.connect(str(work / "q"))
            q = s.makefile("rwb", buffering=0)
            q.readline()
            command(q, "qmp_capabilities")

            def hmp(line):
                return command(q, "human-monitor-command", {"command-line": line})

            def frame(name):
                path = work / (name + ".raw")
                command(q, "pmemsave", dict(val=0x10028000, size=5120*720,
                                          filename=path.name))
                return path

            def input_qmp(events):
                command(q, "input-send-event", {"events": events})
            def key_event(char, down):
                return {"type":"key", "data":{"key":{"type":"qcode", "data":char}, "down":down}}
            def rel(dx, dy):
                return [{"type":"rel","data":{"axis":"x","value":dx}},{"type":"rel","data":{"axis":"y","value":dy}}]
            def verify_hub():
                usb = hmp("info usb")
                print(usb, flush=True)
                check_shared_hub(usb)

            verify_hub()
            for key in ("ret", "right"):
                hmp("sendkey " + key)
                time.sleep(0.7)
            time.sleep(2)
            before = frame("nav-before")
            if args.mode == "timeout":
                navigation_ok = True
                print("Default timeout test: no FreeLoader keystrokes", flush=True)
            else:
                hmp("sendkey down")
                time.sleep(2)
                down = frame("nav-afterdown")
                hmp("sendkey up")
                time.sleep(2)
                up = frame("nav-afterup")
                try:
                    check(before, down, up)
                except ValueError as error:
                    print("FAIL: FreeLoader:", error, flush=True)
                    navigation_ok = False
                else:
                    print("PASS: FreeLoader Up/Down", flush=True)
                    navigation_ok = True
                    for i in range(3):
                        hmp("mouse_move 30 20")
                        hmp("mouse_button 1")
                        time.sleep(.15)
                        hmp("mouse_button 0")
                        hmp("sendkey down")
                        time.sleep(.5)
                        d = frame("repeat-down-" + str(i))
                        hmp("sendkey up")
                        time.sleep(.5)
                        u = frame("repeat-up-" + str(i))
                        check(before, d, u)
                    print("PASS: repeated navigation with simultaneous hub mouse traffic", flush=True)
                    hmp("sendkey f8")
                    time.sleep(2)
                    advanced = frame("advanced")
                    if selection(advanced) == selection(before):
                        raise RuntimeError("F8 did not change the menu")
                    hmp("sendkey esc")
                    time.sleep(2)
                    check(before, down, frame("after-escape"))
                    print("PASS: Escape restored the main menu after F8", flush=True)
                    hmp("sendkey ret")
                    print("Sent Enter on restored ACPI PIC entry", flush=True)
            # Preserve the existing 30-second default path, even on failure.
            time.sleep(72)
            verify_hub()
            print("VM state:", command(q, "query-status"), flush=True)
            markers = (work / "stages").read_bytes()
            print("Handoff markers:", markers, flush=True)
            if args.expect_console and markers not in (b"KQABCD", b"KQABCDJR"):
                raise RuntimeError("USB module startup/shutdown or NT handoff failed")
            if args.expect_companion and markers != b"KQABCDJR":
                raise RuntimeError("companion route release not observed")
            frame("preinput")
            if args.mouse_trajectory:
                # Pointer begins centered on the existing logon OK button.
                input_qmp([{"type":"btn","data":{"button":"left","down":True}}])
                time.sleep(.3)
                input_qmp([{"type":"btn","data":{"button":"left","down":False}}])
                time.sleep(25)
            else:
                hmp("sendkey tab")
                time.sleep(2)
                frame("aftertab")
                hmp("sendkey shift-tab")
                time.sleep(1)
                hmp("sendkey ret")
                time.sleep(18)
            frame("afterenter")
            trajectory_ok = True
            if args.mouse_trajectory:
                # Close the welcome dialog without assuming a mouse speed.
                hmp("sendkey alt-f4")
                time.sleep(2)
                from ntatv_mouse_trajectory import exercise
                trajectory = exercise(work, frame, lambda dx, dy: input_qmp(rel(dx, dy)), time.sleep)
                if args.expect_linear:
                    trajectory_ok = trajectory["exact_linear"] and trajectory["returned_to_origin"]
            else:
                hmp("mouse_move 103 69")
                time.sleep(3)
                frame("aftermouse")
                hmp("mouse_button 1")
                time.sleep(0.3)
                hmp("mouse_button 0")
                time.sleep(3)
                frame("afterclick")
            if args.typing:
                hmp("sendkey meta_l-r")
                time.sleep(2)
                for char in "notepad":
                    hmp("sendkey " + char)
                    time.sleep(.15)
                hmp("sendkey ret")
                time.sleep(4)
                frame("notepad-start")
                if args.latency:
                    # Separate phases: rapid alternation and repeated keys mixed with mouse traffic.
                    # Explicit key release avoids the HMP default hold duration.
                    expected = ["abcdefghijklmnopqrstuvwxyz", "01234567890123456789",
                                "aabbccddeeffgghhiijjkkllmmnnoopp", "zyxwvutsrqponmlkjihgfedcba",
                                "hubkeyboardandmouseworkingtogether"]
                    events=[]
                    for li,line in enumerate(expected):
                        for i,char in enumerate(line):
                            t=time.time_ns()
                            input_qmp([key_event(char, True)]+rel(2 if i%2==0 else -1,1 if i%3==0 else 0))
                            ack=time.time_ns()
                            time.sleep(.045)
                            input_qmp([key_event(char, False)])
                            events.append({"char":char,"send_ns":t,"ack_ns":ack,"release_ns":time.time_ns(),"line":li})
                            time.sleep(.055 if li<2 else .035)
                        input_qmp([key_event("ret",True)])
                        time.sleep(.045)
                        input_qmp([key_event("ret",False)])
                        time.sleep(.15)
                    time.sleep(2)
                    frame("notepad-text")
                    (work/"input-events.json").write_text(json.dumps({"expected":expected,"events":events},indent=2))
                    print("Input events:",len(events),"QMP ack median ms:",round(statistics.median((e["ack_ns"]-e["send_ns"])/1e6 for e in events),3),flush=True)
                    print("PCAP capture files private:",work,flush=True)
                else:
                    for line in ("hubtest", "abc123"):
                        for char in line:
                            hmp("sendkey " + char)
                            hmp("mouse_move 2 1")
                            time.sleep(.22)
                        if line == "hubtest":
                            hmp("sendkey ret")
                    frame("notepad-text")
            verify_hub()
            if args.motion:
                # Allow the latency measurement window to finish first.
                time.sleep(1.5)
                frame("motion-00")
                steps = [4, 8, 12, 20, 32, -32, -20, -12, -8, -4]
                for i, dx in enumerate(steps, 1):
                    input_qmp(rel(dx, 0))
                    time.sleep(.75)
                    frame("motion-%02d" % i)
                (work / "motion-steps.json").write_text(json.dumps(steps))
            shutdown_ok = True
            if args.shutdown:
                hmp("sendkey alt-f4")
                time.sleep(2)
                frame("shutdown-close-notepad")
                hmp("sendkey n")
                time.sleep(2)
                hmp("sendkey meta_l-d")
                time.sleep(2)
                hmp("sendkey alt-f4")
                time.sleep(3)
                frame("shutdown-dialog")
                # The default is Shut down; S can cycle to Stand by.
                frame("shutdown-selection")
                hmp("sendkey ret")
                shutdown_ok = False
                for delay in (5, 10, 15, 20, 30):
                    time.sleep(delay)
                    status = command(q, "query-status")
                    print("Shutdown status", status, flush=True)
                    if status.get("status") == "shutdown":
                        print("QEMU observed guest poweroff", flush=True)
                        shutdown_ok = True
                        break
                    frame("shutdown-after-" + str(delay))
                print("Review shutdown selection locally; running state alone is not a pass.", flush=True)
            print("Review Windows input frames locally; no automatic Windows pass.")
            result = 0 if navigation_ok and shutdown_ok and trajectory_ok else 1
    finally:
        p.terminate()
        try:
            p.wait(timeout=10)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
    if args.latency:
        # Analyze only after QEMU has flushed and closed both private PCAPs.
        from ntatv_hid_latency import analyze
        summary = analyze(work)
        (work / "latency-summary.json").write_text(json.dumps(summary, indent=2))
        print(json.dumps(summary, indent=2), flush=True)
        if not summary["passed"]:
            result = 1
    return result


if __name__ == "__main__":
    raise SystemExit(main())
