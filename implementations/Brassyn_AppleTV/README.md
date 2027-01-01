# Brassyn_AppleTV — Honey Badger Computer (Apple TV 1)

**Native Windows 2000 on a first-generation Apple TV, with experimental two-OS boot research.**

A first-generation Apple TV (A1218) repurposed as a compact, experimental dual-boot computer. Developed by James Temple.

> Because it works… ’nuff said.

## Quick start

Download `Brassyn-Sr-0.1.0-preview-source.zip` and `SHA256SUMS` from [Releases](https://github.com/James-HoneyBadger/Brassyn_AppleTV/releases/tag/v0.1.0-preview). The preserved archive retains the original Brassyn Sr filename. On an x86 Linux host:

```sh
sha256sum -c SHA256SUMS
unzip Brassyn-Sr-0.1.0-preview-source.zip
cd Brassyn-Sr-0.1.0-preview-source
# Debian/Ubuntu prerequisites (other Linux distributions may differ):
sudo apt install build-essential gcc-multilib g++-multilib binutils python3 qemu-system-x86 nasm
make check
python3 emulator/launch.py
```

Start with the diskless emulator. Do not write a physical disk with this package. Supply your own licensed Windows and compatible loader inputs for optional advanced research. The ZIP is source-only; there is no Windows guest, ready-to-flash disk or full installer.

## The two operating systems

| Operating system | Purpose | Current status |
| --- | --- | --- |
| Windows 2000 Brassyn | Native Windows desktop and classic applications | Boots from the actual Apple TV's internal drive; keyboard and mouse usable together through a USB hub |
| Mellivora/OS | Honey Badger Universe's native operating system | Guarded boot and resident runtime research; integration with the final physical dual-boot installation is pending |

HB_Boot provides the two-choice boot menu. Vega/OS, HB BASIC and the original Apple TV OS are no longer product boot options. Diagnostics and recovery remain separate from the operating-system choices.

## Current status — January 1, 2027

The December 28 physical evidence confirms that the original 160 GB Apple TV runs Windows 2000 Professional SP4 natively at 1280×720. The owner has used both keyboard and mouse through one USB hub and loaded an HTTP page in Internet Explorer. The mouse is still slightly rough; the emulator-qualified acceleration-off setting is an optional reversible Windows preference, not a new driver or a proven physical latency fix.

The two-choice menu, USB input regression and guarded handoff fixtures passed the Acer QEMU emulator suite. The January 1 public source export also passed a fresh x86 Linux `make check` (31 Python tests plus native checks), `make emulator-test`, and `make internal-menu-emulator-test`. The downloadable source ZIP was downloaded back and checksum-verified. The completed physical two-OS boot configuration has **not** yet been qualified.

The working Windows installation and bootloader are frozen as the recovery baseline. No reinstall, repartitioning or bootloader replacement is authorized. This independent public source preview is exported from the private research branch; the original development repository and physical baseline remain private and untouched. It is not a turnkey installer.

## SP7 compatibility baseline

Brassyn_AppleTV tracks the same [Project:Brassyn SP7](../../docs/sp7/INSTALL.md) source recipe; the Apple TV boot and storage implementation stays platform-specific. The current physical Windows 2000 SP4 boot remains the protected recovery baseline. The earlier 256 MiB offline QEMU SP7 run passed; the current Apple TV physical installation has not yet been qualified for SP7. The target is to reproduce the complete Project:Brassyn SP7 toolkit and compatibility baseline on a disposable Apple TV-derived candidate before a hardware test.

See [SP7 parity and acceptance gates](docs/sp7-parity.md). No physical disk update or new release is implied.

## Hardware

- First-generation Apple TV (Intel IA-32, 256 MB RAM), original internal disk
- HDMI monitor, keyboard and mouse through a shared external USB hub
- Ethernet networking; Wi-Fi is deliberately out of scope
- Independent rescue USB for diagnostics and recovery

## Build and test

Use an x86 Linux development host with GCC/G++, binutils, Python 3 and QEMU:

```sh
make check
make emulator-test
make internal-menu-emulator-test
```

To launch the standalone diskless emulator and interact with the actual menu:

```sh
python3 emulator/launch.py
```

See [emulator documentation](emulator/README.md) and the [rescue USB image build procedure](rescue/README.md).

These commands build and test source and synthetic fixtures. They do not install Windows or write the physical Apple TV's disk. The emulator is an important qualification gate, not a substitute for real hardware. See [validation](docs/validation.md).

## Installation and recovery kit

[Start here: installation, backup and rescue guide](install/README.md). The kit covers keeping the original internal drive, selecting a compatible replacement drive, removable USB boot, extracting and restoring the original image, and emulator testing. It includes source and image creation/verification tools, not Apple or Microsoft intellectual property. Physical dual-boot deployment and Windows USB boot remain unqualified.

## Documentation

- [Architecture and boot menu](docs/architecture.md)
- [Native handoff and payload format](docs/handoff.md)
- [Installation and preservation policy](docs/installer.md)
- [Validation and release gates](docs/validation.md)
- [USB recovery and backup](docs/apple-tv-usb-first.md)
- [Windows keyboard and mouse qualification](docs/nt-usb-input-qualification.md)
- [USB companion routing and mouse tuning](docs/apple-tv-1-usb-companion-investigation.md)
- [Historical laboratory records](docs/history.md)

## Licensing

Project source: GPL-3.0-only ([LICENSE](LICENSE), [source provenance](docs/provenance.md), [third-party notices](THIRD_PARTY_NOTICES.md)). Windows 2000, Microsoft binaries and product keys, NTATV binaries, proprietary Apple recovery files, and owner-local disk images are not distributed. Supply your own lawfully licensed Windows media and compatible loader files.

## Project:Brassyn

This implementation is maintained in the [unified Project:Brassyn repository](https://github.com/James-HoneyBadger/Project_Brassyn). Existing release archives and checksums remain available at their original release locations.
