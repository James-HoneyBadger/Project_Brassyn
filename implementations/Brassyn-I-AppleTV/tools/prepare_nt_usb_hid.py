#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline research only; neither profile is cleared for physical deployment.
The expanded EHCI profile stalled at boot video during its first emulator test.
The UHCI-only profile is a separate, unqualified isolation candidate.
"""
import pathlib, struct, sys
import hivex
if len(sys.argv) != 4 or sys.argv[1] not in ("--experimental-ehci", "--uhci-only"):
    raise SystemExit("usage: prepare_nt_usb_hid.py {--experimental-ehci|--uhci-only} INPUT NEW_OUTPUT")
expanded = sys.argv[1] == "--experimental-ehci"
source, output = map(pathlib.Path, sys.argv[2:])
if not source.is_file() or output.exists() or source.resolve() == output.resolve():
    raise SystemExit("require existing input and distinct unused output")
h = hivex.Hivex(str(source), write=True)
select = h.node_get_child(h.root(), "Select")
current = h.value_dword(h.node_get_value(select, "Current"))
default = h.value_dword(h.node_get_value(select, "Default"))
if current != default or not 1 <= current <= 999:
    raise SystemExit("Current and Default disagree; inspect manually")
root = h.node_get_child(h.root(), f"ControlSet{current:03}")
if not root:
    raise SystemExit("control set missing")
def key(path):
    n = root
    for name in path.split("\\"):
        n = h.node_get_child(n, name) or h.node_add_child(n, name)
    return n
def put(path, name, value, typ=None):
    n = key(path)
    typ = typ or (4 if isinstance(value, int) else 1)
    raw = struct.pack("<I", value) if typ == 4 else (value + "\0").encode("utf-16le")
    old = next((v for v in h.node_values(n) if h.value_key(v).lower() == name.lower()), None)
    if old and h.value_value(old) != (typ, raw):
        raise ValueError(f"Conflicting existing setting: {path}\\{name}")
    h.node_set_value(n, dict(key=name, t=typ, value=raw))
services = [
    ("usbehci", "Base", 1, "USB 2.0 Enhanced Host Controller"),
    ("usbhub20", "Base", 1, "USB 2.0 Hub"),
    ("mouhid", "Pointer Port", 0, "HID Mouse Driver"),
]
for name, group, error, display in services:
    if not expanded and name != "mouhid":
        continue
    path = "Services\\" + name
    for label, value in [("Type", 1), ("Start", 3), ("ErrorControl", error), ("Group", group), ("DisplayName", display)]:
        put(path, label, value)
    put(path, "ImagePath", "system32\\DRIVERS\\" + name + ".sys", 2)
for name in ("UseOnlyMice", "TreatAbsoluteAsRelative", "TreatAbsolutePointerAsAbsolute"):
    put("Services\\mouhid\\Parameters", name, 0)
usb = "{36FC9E60-C465-11CF-8056-444553540000}"
hid = "{745A17A0-74D3-11D0-B6FE-00A0C90F57DA}"
mouse = "{4D36E96F-E325-11CE-BFC1-08002BE10318}"
mappings = [
    ("pci#cc_0c0300", "uhcd", usb),
    ("pci#cc_0c0320", "usbehci", usb),
    *[(f"pci#ven_8086&dev_{i:04x}", "uhcd", usb) for i in range(0x27c8, 0x27cc)],
    ("pci#ven_8086&dev_27cc", "usbehci", usb),
    ("usb#root_hub", "usbhub", usb),
    ("usb#root_hub20", "usbhub20", usb),
    ("usb#class_03", "hidusb", hid),
    ("hid_device_system_mouse", "mouhid", mouse),
]
for ident, service, guid in mappings:
    if not expanded and not (ident.startswith("pci#ven_8086&dev_27c") and service == "uhcd" or service == "mouhid"):
        continue
    path = "Control\\CriticalDeviceDatabase\\" + ident
    put(path, "Service", service)
    put(path, "ClassGUID", guid)
h.commit(str(output))
print(f"Prepared ControlSet{current:03}; LastKnownGood untouched: {output}")
