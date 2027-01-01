# Reuse the original internal drive (no case opening)

## A. Existing Honey Badger Computer / Brassyn installation

If Windows boots on the internal disk, treat that installation as the baseline. Keep the bootloader, EFI and boot partitions intact. Do not reinstall Windows simply to install the revised menu. Back up from a clean shutdown via the independent rescue USB; record the full disk and exact partition hashes. Test changes against a disposable QEMU overlay. Physical changes require their own qualified, reversible patch and approval; no generic in-place partition migration is available yet.

## B. Factory Apple TV disk

This route is intended to allow a user to repurpose their original drive without removing it. The final two-OS install and in-place writer are **not yet released**.

1. Make and verify a full original-disk backup from rescue Linux using [backup](backup.md); keep the original rescue stick intact.
2. Obtain the [required components](components.md). Build and test the source on the workstation. Obtain a known-working compatible owner-local HFS+ boot volume; do not assume extracting a stock partition creates a suitable prepared loader image.
3. Stage an entirely offline image using [offline staging](staging.md). Test the exact geometry and both OSes in a private emulator copy.
4. Before writing any original drive, require a physically qualified installer for that layout, verified rollback, and a separately approved in-place procedure that confirms no internal partition is mounted. The current offline assembler does not meet this deployment gate.

A 160 GB internal Windows configuration has been demonstrated. The 40 GB layout and fresh dual-OS installation on the original disk are not yet hardware-qualified. Do not write the offline candidate to the Apple TV through Penbuntu.

## Rollback

Keep the verified stock or working-system image, rescue USB and independent reader access. If a future qualified installation fails, restore only from the exact corresponding backup and verify bytes before boot. Do not destroy the only backup or overwrite an unrelated disk.
