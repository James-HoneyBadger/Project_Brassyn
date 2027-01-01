# Removable USB boot and rescue

This route keeps the original drive in place. It has two separate purposes: a **known-good independent rescue USB** for backup/recovery, and an expendable Honey Badger Computer USB for testing (eventually running the full system directly from removable media).

## 1. Rescue image

Use the owner-provided compatible Apple loader, original recovery files and a working rescue environment. These are not shipped with the repository. You can copy the recovery partition from a [verified original image](backup.md); a stock recovery partition is not automatically a working Linux rescue USB or the required prepared 64 MiB HFS+ volume.

Prepare a 64 MiB HFS+ recovery-volume copy with the compatible loader and recovery environment, preserving boot configuration and blessing. Obtain a SHA-256 from the verified source volume.

```sh
python3 tools/installation_kit.py build-rescue /private/recovery-hfs.raw \
  /private/hbc-rescue.img --volume-sha256 VOLUME_SHA256 --sectors USB_SECTOR_COUNT
```

Replace placeholders with real values. Measure the intended USB's exact capacity in 512-byte sectors rather than guessing from its advertised size. The resulting .img and .media.json are built locally and padded to that exact geometry; both GPT copies and the recovery volume are readback-verified. It is not automatically boot-qualified. See [media write and readback](media.md), then test the target Apple TV's known recovery boot procedure without writing to its internal disk. Keep a verified known-good rescue stick separately.

## 2. HB_Boot diagnostic USB

Build the native HDMI-only menu with `make build/mach_kernel`, not the QEMU binaries. On a disposable copy of a compatible blessed recovery volume, install the new project `mach_kernel` in place of its previous payload, preserving the owner's compatible loader and boot plist. A new volume requires a compatible HFS+ authoring/blessing workflow; a generic FAT32 stick is not a substitute.

For the repository's specifically supported same-size, single-extent HFS+ kernel replacement, `tools/replace_hfs_kernel.py` checks the old and new exact kernel bytes, HFS catalog, blessing IDs and boot plist. It refuses different sizes/invalid geometry. Do not force it on an arbitrary factory volume. Build the GPT image using step 1; record and verify the exact image hash. Boot the expendable stick using the established Apple TV recovery-USB procedure. Test HDMI first, then the gated physical input candidate; never put an emulator image on hardware.

## 3. USB-only Honey Badger Computer runtime

The experimental resident Mellivora build can embed the matching G3 kernel and live archive in the menu without a physical disk write:

```sh
make build/mach_kernel.resident G3_KERNEL=/private/g3-kernel.bin G3_ARCHIVE=/private/g3-live.arc
```

Use the correct G3 artifacts from the matching [Mellivora Apple TV branch](components.md). It is an experimental RAM runtime, not a full persistent USB installation. Retain the known-good rescue/diagnostic path and qualify the candidate first.

**Windows 2000 Brassyn from USB remains a development gate.** It needs compatible loader-side USB storage and Windows boot-start host-controller, hub and USB storage drivers with correct disk mapping. The working internal IDE Windows installation is not a USB boot image. Do not clone that private installation onto USB expecting Windows to run. A proper USB-only two-OS candidate must boot with the internal disk absent or write-blocked in the emulator, then pass actual hardware qualification before release.

This route must never silently fall back to or modify the internal disk. See [validation](../docs/validation.md).
