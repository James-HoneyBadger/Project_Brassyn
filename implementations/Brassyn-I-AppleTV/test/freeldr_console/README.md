# FreeLoader USB console research (emulator only)

The fixed-address module is for the exact pinned NTATV FreeLoader revision
used in the private HB Anarchy Windows 2000 research. It starts supported
emulated UHCI/EHCI controllers after the prior loader has stopped them,
accepts keyboard navigation, ignores mouse menu events, and stops both
controllers before the original NT handoff. It does not replace a Windows
driver, and is not a physical bootloader, installer or standalone NTATV.

Run `sh test/freeldr_console/build.sh` to build in an isolated temporary
directory. The source-only patch leaves normal HB loader files untouched.
The tested module SHA-256 is
`8f1b954164023200fdd106a1c3847a409b0de090390c1d2222d2f53e88f65bc0`;
the branch source reproduced it byte-for-byte on Acer.

## Private integration contract

The privately prepared original NTATV Mach-O must be 379392 bytes and
SHA-256 `3bcf921e284cd7419768319f5ff1d7461cabbf902b3d586c17fa76d23ff64b36`.
The original private wrapper validates the digest, plans its reserved
32 MiB staging root at 0x05300000, stops USB, and stages that known
payload at 0x05310000. Only after verifying the fixed root and payload
bounds, copy the module's binary to 0x05400000, less than 1 MiB, within
the reserved root and above the staged payload. No hardware wrapper
changes are authorized. The module additionally checks the projected
reserved EFI descriptor, pool bounds, CPU mode in the controller gates,
and separate boot arguments.

In the private emulator-only instrumentation path, replace exactly
three MachVtbl pointer immediates (offsets into the staged Mach-O, not
the disk) only after byte-for-byte comparison with their original values:

| Offset | Original | New symbol |
|---|---|---|
| 0x317a | 0x129ef3 | hb_console_hit |
| 0x3184 | 0x129ef9 | hb_console_get |
| 0x321a | 0x112130 | hb_console_stop |

Use addresses printed by the module build, not stale constants. The
private wrapper's existing disk/ACPI patches remain unchanged. The module
calls the original prepare routine at 0x112130 after stopping USB.
Debugcon K marks module startup, Q verified shutdown, and ABCD the
existing NT handoff. Failed shutdown halts the candidate. Initialization
failure paths are not fault-injection qualified. This fixed-address
research module must not be deployed on physical hardware.

## Acceptance

Both keyboard and mouse must remain connected through the same hub from
cold boot, through FreeLoader and Windows. No single-device or hub-bypass
test qualifies the project. The private replay disables PS/2 and
networking, verifies topology before and after boot, and snapshots the
disk. QEMU's full-speed hub does not represent the physical ICH7 EHCI
high-speed multi-TT hub with low-speed devices. Successful emulation
cannot establish physical input reliability.

No private loader binary, Windows files, captures or drive images belong
in this repository.