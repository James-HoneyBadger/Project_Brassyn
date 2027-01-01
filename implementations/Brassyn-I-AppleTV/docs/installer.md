# Installation and preservation policy

**Do not reinstall or repartition the working Apple TV.** This branch maintains the existing native Windows 2000 Brassyn installation and bootloader. The final two-OS internal boot layout with Mellivora/OS is a development target, not a release-ready installer.

For scenario-by-scenario installation and backup instructions start with the [installation kit](../install/README.md). This document defines the current development safeguards.

## Current scope

- Windows 2000 Brassyn and Mellivora/OS only.
- Keep the original 160 GB disk and its current boot partitions intact.
- Test using private, disposable copies and Acer QEMU before any physical change.
- Keep independent rescue USB and verified backups separate.
- Never distribute owner's Windows installation, NTATV or Apple binaries, keys, hives, disk images or backup data.

## Offline dual-OS staging

`tools/multiboot_stage.py` stages a new HBBOOT2 catalog using externally supplied exact SHA-256 pins and the native validator. Supply the Mellivora kernel and archive via `--kernel` and `--archive`. For the private two-OS profile also supply `--include-brassyn --ntatv PATH`. Supply `--pins`, `--mellivora`, `--validator` and `--output` as required by the tool. Pins must identify exactly kernel, archive and ntatv for the two-OS profile. A Mellivora-only stage is strictly diagnostic. Older four-target catalogs must not be staged as new deployment candidates.

`tools/install_image.py` and the separate offline assembly research operate on new regular-file candidates. A catalog is not an operating system installation. Do not copy a PC MBR or relocate NTFS blindly; Apple GPT, FreeLoader enumeration, registry mappings and recovery must remain consistent.

## Independent preflight

```sh
python3 tools/installer_preflight.py candidate.img pins.json
```

The independently recorded manifest specifies the profile, exact image size, ordered GPT layout, MBR SHA-256 and full SHA-256 for each allocated partition. Use verified staging records, not hashes blindly regenerated from the candidate. The preflight checks layout, catalog IDs, sector mapping and partition hashes. It never authorizes physical installation or proves bootability. Its successful result is `OFFLINE_EXTENTS_VERIFIED_NOT_INSTALL_READY`.

## Hardware gate

1. Preserve the working baseline and separate verified rollback data.
2. Prepare and qualify a new disposable emulator copy, including both OS handoffs and input, disk isolation and shutdown.
3. Verify the exact hardware-specific plan and unchanged bootloader/partition expectations.
4. Obtain explicit owner approval before any physical deployment. Stop if an unexpected write, unverified backup, or regression is found.

For read-only backup and independent rescue, see [USB recovery](apple-tv-usb-first.md). Historical assembly layouts and experiments remain in Git history and [laboratory records](history.md); they are not installation instructions.
