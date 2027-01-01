# Engineering build notes

The repository publishes source and the engineering scripts used to develop P0–P10. The [0.1.0 developer preview](https://github.com/James-HoneyBadger/Brassyn_AppleTVII/releases/tag/v0.1.0-preview) includes the physically demonstrated P10 firmware, redistributable BIOS and boot components, a synthetic disk, and the separate corresponding-source archive. For the ready-made kit, follow the [installation guide](INSTALL.md). This document describes a source rebuild, not a requirement for trying the preview. The existing build scripts require pinned dependencies; the original full P10 dependency preparation and packaging sequence is not yet a one-command clean-room build.

## Requirements

Bash, Git, Python 3, GNU Make, NASM, ARM64 bare-metal GCC/binutils (`aarch64-elf-*`), and, for SeaBIOS, an i686 cross-toolchain and Clang. The historical raw-image packaging script uses macOS hdiutil. See [pinned sources](UPSTREAM.md).

The original scripts use an environment variable called `HB_JOB_DIR` as an isolated build directory. On another machine, supply your own fresh absolute directory; the private HBU launcher named in script error messages is not necessary if this variable is provided.

For the early P0 display/RAM probe (not yet an emulator), from the source root:

```sh
export HB_JOB_DIR="$(mktemp -d)"
bash scripts/build-probe.sh
```

## P10 firmware build entry point

P10 uses the P4 firmware source and applies later Tiny386 patches. Prepare a Circle ARM64 Pi 3/Zero 2 W tree at the pinned revision (with the P3 SDHCI, SD, FatFs and filesystem libraries built), a Newlib cross-build with its source in `newlib/` and outputs in `build/aarch64-elf/newlib/`, and the pinned Tiny386 source. Inspect the scripts and Makefiles for exact expectations.

```sh
export HB_JOB_DIR="$(mktemp -d)"
bash scripts/build-p4.sh /absolute/path/to/p3-circle /absolute/path/to/newlib-workspace /absolute/path/to/tiny386
```

Build the two BIOS ROMs in a separate fresh directory with `scripts/build-p4-bios.sh` and the pinned Tiny386 tree. These commands track the actual engineering recipe; a complete independent build and Windows guest setup has not yet been qualified.

The physical SD card's FAT32 boot partition contained `bootcode.bin`, `start.elf`, `fixup.dat`, `bcm2710-rpi-zero-2-w.dtb`, `kernel8.img`, `config.txt`, `BIOS.BIN`, `VGABIOS.BIN` and `DOSDISK.IMG`, together with license notices. Example firmware config:

```ini
arm_64bit=1
kernel=kernel8.img
kernel_address=0x80000
enable_uart=1
gpu_mem=64
```

The guest disk filename is historical; it can contain a lawfully obtained, prepared Windows 2000 guest. The firmware accepts raw disk images or the project's fixed-capacity sparse format. `scripts/pack-sparse-disk.py` creates a new sparse container from an existing disposable raw disk file. Do not use an original or irreplaceable disk, and never point the scripts at a physical disk device. Test with a separate, expendable SD card. The Windows guest disk and installation media are not distributed.

Synthetic regression sources are under `guest/` and `tests/`. Historical proxy test scripts assume appropriate QEMU binaries and disposable raw image files. They do not establish physical hardware compatibility by themselves.

Because the project is still experimental and Windows 2000 is unsupported, keep the guest offline while testing.
