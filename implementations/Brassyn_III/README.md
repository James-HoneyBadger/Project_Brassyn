# Brassyn_III

**Windows 2000 Professional on a Raspberry Pi Zero 2 W — no Linux host.**

Brassyn III is a standalone, bare-metal ARM64 firmware that emulates an x86 PC locally on the Raspberry Pi Zero 2 W. On January 1, 2027, it booted Windows 2000 Professional to the Explorer desktop, accepted physical mouse input, opened Windows Explorer, ran FreeCell with multiple successful moves, and executed `DIR` in the Windows command prompt to list the guest's C: drive.

## Physical demonstration — January 1, 2027

### Windows 2000 Command Prompt — directory listing

[![Windows 2000 Command Prompt showing DIR on the guest C drive](docs/images/windows-2000-dir-on-pi-zero-2-w.webp)](docs/images/windows-2000-dir-on-pi-zero-2-w.webp)

Windows 2000 build 2195: `C:\>dir` lists the guest C: drive and returns to the prompt. No USB thumb drive was attached during this run.

### FreeCell — after four moves

[![FreeCell Game 1942 after four moves with four occupied free cells](docs/images/freecell-four-moves-on-pi-zero-2-w.jpeg)](docs/images/freecell-four-moves-on-pi-zero-2-w.jpeg)

FreeCell Game #1942 after four successful moves, with all four free cells occupied, on the earlier Pi Zero 2 W with a black heatsink.

Both photographs were taken by the owner on two separate physical Raspberry Pi Zero 2 W units: the bare board for CMD and the heatsink-equipped board for FreeCell. External USB mass-storage access is not qualified by these demonstrations.

## What is it?

The Raspberry Pi starts directly in Brassyn III firmware using the Circle bare-metal framework. An adapted Tiny386 interpreter and PC device models execute an x86 guest with SeaBIOS, VGA display, emulated IDE storage and PS/2 input bridged from USB HID. The guest disk is stored locally on the SD card. Windows is an **x86 guest**, not an ARM port or native ARM executable.

No Raspberry Pi OS, Linux host, remote desktop or host PC is required at runtime. QEMU hardware proxies and x86 references were used during development and qualification, but QEMU is not running on the physical device.

## Hardware and software

| Component | Implementation |
|---|---|
| Physical host | Raspberry Pi Zero 2 W, Cortex-A53, 512 MiB RAM |
| Native firmware | ARM64 / Circle |
| Guest CPU | Tiny386 x86 interpreter, with integration patches |
| PC BIOS / VGA BIOS | SeaBIOS, built with Tiny386's upstream patch and config |
| Guest RAM | 128 MiB in the qualified configuration |
| Display | HDMI host framebuffer, emulated VGA guest |
| Storage | SD/FAT32-backed virtual IDE disk, raw or custom sparse container |
| Input | USB HID to emulated PS/2 keyboard/mouse |
| Guest | Owner-provided Windows 2000 Professional installation |

## Status — January 1, 2027

- Physical NT boot, graphical logon, Explorer desktop, Start menu and folder navigation: demonstrated.
- Physical mouse movement, menu interaction and FreeCell card moves: demonstrated.
- **[Windows 2000 CMD and guest C: drive directory listing: PASS](docs/QUALIFICATION.md#physical-windows-2000-command-prompt-test)**. No USB thumb drive was attached for this run.
- **[Physical USB hub test passed](docs/QUALIFICATION.md#physical-p10-usb-hub-test)** on the Pi Zero 2 W. The P10 diagnostic detected the A key, mouse movement, left click and release with both devices connected. The Windows command-prompt run adds functional guest interaction; a dedicated combined keyboard/mouse Windows diagnostic remains to be recorded.
- Initial boot and hardware detection are very slow. An invalid system time warning remains to be investigated.
- Stable reboot/shutdown, disk durability, comprehensive device coverage, sound, networking and performance tuning remain to be qualified.

This is an experimental hobby project, not a production operating system or a supported modern Internet workstation.

[Build and hardware qualification](docs/QUALIFICATION.md) · [Build notes](docs/BUILD.md) · [Roadmap](docs/ROADMAP.md) · [Upstream credits](docs/UPSTREAM.md)

## Rebuild P10

With the [build tools](docs/BUILD.md) installed, run this from the Project_Brassyn repository root.

```sh
bash implementations/Brassyn_III/scripts/build-p10.sh
```

Clean builds on macOS and Debian 13.5 under WSL2 produced identical SHA-256 checksums for all 19 output files. Both builds reproduced the exact 613,384-byte kernel in the developer preview. See the [test results and toolchain versions](docs/QUALIFICATION.md#reproducible-p10-builds).

## Source and distribution

This directory contains the P10 engineering sources and rebuild tools. It includes firmware, integration patches, synthetic guest probes and build/test scripts. The Git source tree does **not** contain Windows installation media, Windows binaries, product keys, private guest disks, BIOS or firmware binaries. A separate release provides the redistributable emulator and original diagnostic only. Supply your own lawfully obtained guest installation and build dependencies; use separate, disposable test media.

**[Download the 0.1.0 developer preview](https://github.com/James-HoneyBadger/Brassyn_III/releases/tag/v0.1.0-preview).** It includes the exact qualified ARM64 firmware, open-source BIOS, boot configuration, original synthetic HID test disk, setup instructions, corresponding-source archive and checksums. The Raspberry Pi DTB is fetched from the pinned official source by the setup helper. No Microsoft guest is included. The release ZIP and corresponding-source archive were downloaded from GitHub and checksum-verified. The complete preview kit still awaits a physical retest. Start with the [online installation guide](docs/INSTALL.md), or the included `INSTALL.md`.

## Credits

Brassyn III builds on the excellent upstream work of Circle by René Stange and contributors, Tiny386 by Chunhui He, SeaBIOS contributors, Newlib, FatFs and Raspberry Pi firmware. The integration and qualification were performed with AI assistance. See [upstream revisions and license details](docs/UPSTREAM.md).

Brassyn III project-owned source is licensed GPL-3.0-or-later. Upstream components retain their respective licenses. Windows and Windows 2000 are Microsoft products; this independent project is not affiliated with Microsoft or Raspberry Pi.

*Obsolescence is an opinion.*

— James / Honey Badger Universe

## Project:Brassyn

This implementation is maintained in the [unified Project:Brassyn repository](https://github.com/James-HoneyBadger/Project_Brassyn). Existing release archives and checksums remain available at their original release locations.
