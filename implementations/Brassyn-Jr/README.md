# Brassyn Jr.

**I got Windows 3.1 running on a LilyGO TTGO VGA32 v1.4. Yes, an ESP32.**

On December 29, 2026, I took my Vega I board down a rather ridiculous rabbit hole. I started with a 286 boot probe, got MS-DOS 6.22 to boot, and worked through a HIMEM issue. Then came the Windows 3.1 splash screen. I honestly wasn't expecting much beyond that.

And then Program Manager appeared. I opened Control Panel. I played Solitaire. It was a bit sluggish, as expected, but remarkably usable. Getting Windows to load was amazing enough; actually using it on this tiny board was something else entirely.

<img src="docs/images/vega-i-launcher.jpg" alt="My Vega I 286 Lab launcher with Windows 3.1 VGA selected" width="420">

*My original Vega I launcher, with the Windows 3.1 VGA entry highlighted before I installed its disk image.*

| Windows 3.1 starting | Playing Solitaire |
| --- | --- |
| ![Windows 3.1 splash screen on my physical Vega I board](docs/images/vega-i-windows31.jpg) | ![Solitaire running on my Vega I with a visible score](docs/images/vega-i-solitaire.jpg) |

These are photographs of my actual setup, not desktop screenshots or mockups. The VGA monitor, PS/2 keyboard and mouse are connected to the board. No host PC is rendering Windows for it.

This is Brassyn Jr., my personal Honey Badger experiment.

I built Brassyn Jr. as an offline adaptation of the excellent [FabGL2 PCEmulator](https://github.com/fdivitto/FabGL2) by Fabrizio Di Vittorio and contributors, not an independently written x86 emulator, a native x86 CPU or a Windows clone. The ESP32 runs the emulator firmware locally; DOS and Windows execute as x86 guests. No remote desktop or host PC supplies the VGA output.

## What worked on hardware

- 80286-mode boot probe from SD; VGA text and keyboard.
- MS-DOS 6.22 on a FAT16 virtual hard disk; directory listing, file creation and readback.
- HIMEM and DOS in the high memory area; 639 KiB conventional RAM and 1,024 KiB XMS reported by MEM (960 KiB XMS free).
- Windows 3.1 via `WIN /S`, Program Manager, Control Panel and Solitaire; a moved card and score visible. I found it usable, if somewhat sluggish. No measured speed claim is made.

See [hardware qualification](docs/qualification.md). A downloadable developer preview is available; it is an experimental app-only firmware reference, not a supported general-purpose release. Intermittent early DOS startup was observed; a subsequent normal boot, XMS report and Windows session succeeded. Endurance and repeated cold boots remain unqualified.

## Hardware and design

- LilyGO TTGO VGA32 v1.4, ESP32-PICO-D4 rev 1.1, 240 MHz, 4 MiB flash; 8 MiB installed PSRAM, 4 MiB mapped by ESP-IDF.
- Guest memory: 640 KiB nominal conventional, 1 MiB XMS, other reserved address space; 286 Standard Mode and VGA.
- Real VGA monitor, PS/2 keyboard/mouse, removable MBR/FAT32 microSD; raw guest disk images.
- Tested flash/PSRAM clock 40 MHz; rev-1 PSRAM cache workaround retained, task-level 286 dispatch moved to mapped flash, app partition matched to the existing Vega I layout. Local-only disk images; network-download UI disabled.

## Download the developer preview

**[Brassyn Jr. 0.1.0 — First Physical Preview](https://github.com/James-HoneyBadger/Brassyn-Jr/releases/tag/v0.1.0-preview)** includes the exact physically demonstrated app-only ESP32 firmware, original synthetic 286 boot probe, launcher configuration, checksums, corresponding-source archive and installation notes. It is not a full-device image and requires the verified compatible existing bootloader and factory app partition. No DOS/Windows guest disk is included. The ZIP and separate corresponding-source archive were downloaded back from GitHub and verified against the published SHA-256 manifest.

**Start here:** download the preview ZIP, `SHA256SUMS`, and the corresponding-source archive if you intend to build or study the emulator. Verify the manifest (`sha256sum -c SHA256SUMS` on Linux or `shasum -a 256 -c SHA256SUMS` on macOS), extract the preview ZIP and follow its `INSTALL.md`. For the installation scope and chip/partition checks, see [the online release guide](docs/INSTALL.md).

## Build the reference

Requires ESP-IDF **v6.1.1**, its matching Xtensa ESP32 compiler/toolchain, Git, Python 3 and NASM (optional boot probe). Use the ESP-IDF installation instructions and activate its environment. Run `./scripts/build.sh` from a fresh project checkout. It obtains the exact upstream source revision `9699ee87c7751a0ac78571cc2ee8e9862e6cc707`, applies the reference patch, uses the captured ESP32 configuration and builds locally. `./scripts/boot-probe.sh` creates the original 1.44 MiB boot-test floppy.

The original demonstrated application binary was 998,608 bytes, SHA-256 `c094334e32434843bb0104cc23537de1e67994c76dabe518a9648474bb6023b0`. Build timestamps and environment can change the digest. The public wrapper is new and has not yet been independently build-qualified; the underlying configuration and patch are from the physically demonstrated build.

## Install and boot

**Back up your own board first.** This reference was installed as an app-only update on a pre-existing Vega I ESP-IDF 6.1 partition layout. Verify your chip, flash capacity, bootloader and partition table against the build. Do not flash an unknown board, overwrite a partition table, NVS or a bootloader casually. The tested factory app offset was `0x10000` and the factory partition size 1,536,000 bytes; this is not a universal flashing instruction. A fresh board requires a separate, verified full installation procedure.

Prepare a spare MBR/FAT32 SD card; copy `config/mconfs.txt` to its root and the generated `vega286.img` if desired. Use your own legally acquired DOS and Windows installation media to install onto raw virtual disks (the demonstrated geometry is 64 cylinders / 16 heads / 63 sectors, total 33,030,144 bytes). Name them as in `mconfs.txt`, or edit the launcher. Use standard VGA and Microsoft/IBM PS/2 mouse; do not require 386 enhanced mode. Start Windows with `WIN /S`. Allow time for the desktop and groups to load.

No Microsoft software, proprietary guest disk images, original firmware backups, ROM dumps, credentials or proprietary application assets are distributed here. The release includes only the original synthetic diagnostic floppy in addition to the app firmware and launcher. Use the app-only developer preview on the verified reference layout or build locally; supply your own guest media. FreeDOS is an alternative for DOS-only experiments but wasn't the physical DOS qualification used here.

## License and credits

GPL-3.0; see [LICENSE](LICENSE) and [NOTICE](NOTICE). All upstream emulator, BIOS and VGA work is credited to Fabrizio Di Vittorio and FabGL2 contributors. HBU's contribution is the Vega I hardware-specific adaptation, offline launcher configuration, boot probe, installation and real-board qualification. Microsoft Windows and MS-DOS are Microsoft products; this project is not affiliated with Microsoft or LilyGO.

## Project:Brassyn

This implementation is maintained in the [unified Project:Brassyn repository](https://github.com/James-HoneyBadger/Project_Brassyn). Existing release archives and checksums remain available at their original release locations.
