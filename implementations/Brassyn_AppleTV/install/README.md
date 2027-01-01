# Honey Badger Computer installation kit

**First-generation Apple TV (A1218 / AppleTV1,1) only.** Windows 2000 Brassyn and Mellivora/OS are the only product operating systems. The source kit documents original-disk, replacement-disk and removable-USB research paths. It is not a qualified complete installer, and no Apple or Microsoft operating system files are distributed. Download the [source preview](https://github.com/James-HoneyBadger/Brassyn_AppleTV/releases/tag/v0.1.0-preview) or clone the repository for the diskless emulator.

## Choose the route

| Scenario | What you need | Current status |
| --- | --- | --- |
| [Preserve or reuse the original internal drive](original-drive.md) | Working independent rescue USB, owner-local backup, licensed Windows media | Internal Windows desktop demonstrated; fresh two-OS installation still gated |
| [Install a supplied replacement disk](replacement-drive.md) | Compatible drive, adapter, full verified image with matching geometry | Image preparation and readback procedure; full dual-boot replacement not hardware-qualified |
| [Boot from USB without changing the internal drive](usb.md) | Expendable USB stick, compatible Apple loader and recovery volume | Recovery/menu diagnostics supported; standalone Mellivora RAM path experimental; Windows-from-USB not qualified |
| [Back up or restore the original image](backup.md) | Rescue environment, trusted LAN or external disk reader, private storage | Read-only extraction, independent digest and offline manifest supported |
| [Try the emulator first](../emulator/README.md) | Linux, QEMU and the source kit | Menu, input and handoff fixtures passed on Acer |

**Read this before doing anything:** a passing offline hash or emulator test is not authorization to install. The current maintainer's working Windows disk and bootloader are frozen; nothing in these instructions authorizes changes to that machine. No destructive command needs to be run to build or test the kit.

## Included

- HB_Boot source, two-choice menu, native adapters and optional diagnostic/resident builds.
- Diskless Apple TV emulator, synthetic fixtures and regression tests.
- Offline original-disk backup manifest, GPT partition extraction, recovery USB image creation and file verification: `tools/installation_kit.py`.
- Apple recovery GPT assembler, payload stager, HBFS builder integration, offline installer preflight, Windows layout experiments and recovery instructions.
- A [component checklist](components.md), [burn/readback guide](media.md), and [current qualification gates](../docs/validation.md).

The image creation tools only accept ordinary files. The full final internal image is still a development goal; the present assembler is not a universal Windows installer. Do not flash a file labeled OFFLINE, QEMU or NOT_INSTALL_READY as a complete system.

## First steps

```sh
git clone https://github.com/James-HoneyBadger/Project_Brassyn.git
cd Project_Brassyn/implementations/Brassyn_AppleTV
make check
make emulator-test
make internal-menu-emulator-test
python3 emulator/launch.py
```

Use a clean x86 Linux worktree with GNU Make, GCC/G++ (IA-32 output), binutils, Python 3, NASM for Mellivora and QEMU. Build artifacts remain under build/ or in a separate owner-local directory. Never copy your own recovery volume, Windows disk, keys or original backup into the repository.
