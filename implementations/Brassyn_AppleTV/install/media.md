# Writing and verifying a qualified image

This is a general whole-media procedure for a verified rescue image or an independently qualified exact-geometry internal image. It is **not** approval to flash the current research installer output.

## Before any write

- Back up anything on the destination. Writing a whole-disk image destroys all existing destination contents, including partition tables.
- Never write a disk marked OFFLINE, QEMU, NOT_INSTALL_READY or a partial file as a complete Honey Badger Computer system. A rescue image must be independently prepared for rescue; a stock recovery backup is not a system installer.
- Only use a source regular-file image with a recorded SHA-256 and exact byte count. Compare independently using:

```sh
python3 tools/installation_kit.py verify-image /private/qualified.img \
  --sha256 EXPECTED_SHA256 --bytes EXPECTED_BYTES
```

- Attach only the expendable destination. Identify its **whole physical disk** by model, serial, bus and capacity; 512-byte logical sectors and exact image byte length are required. Do not use a partition, a system disk or your only backup. Exact geometry matters for the backup GPT header. Never blindly use an image built for a different drive.
- Eject/unmount all destination partitions, but retain the device connection. Do not let a desktop automount it during verification.

## Linux workstation

Use `lsblk -b -o NAME,SIZE,LOG-SEC,MODEL,SERIAL,TRAN,TYPE,MOUNTPOINTS` to identify the destination. An external disk reader may report a USB bridge model; verify the actual disk and exact capacity independently. Use a stable `/dev/disk/by-id/...` whole-device path (not one ending in a partition number). Use a trusted disk imaging utility's **restore disk image** mode, selecting the verified image and that destination. Confirm the destination identity and full destructive write in its dialog.

For experienced Linux users, the equivalent **destructive** command, only after the checks above and explicit destination confirmation, is:

```sh
sudo dd if=/private/qualified.img of=/dev/disk/by-id/VERIFIED_TARGET_ID bs=4M conv=fsync status=progress
```

The device identifier is deliberately a placeholder. Stop unless the image and target match exactly in bytes and the selected whole device is the expendable destination.

After the write completes and device is flushed, unmount any automatically mounted destination partitions. Read back the entire exact-geometry device:

```sh
sudo sha256sum /dev/disk/by-id/VERIFIED_TARGET_ID
```

This is a read-only comparison: replace the placeholder with the independently selected device. Compare the result to the expected full SHA-256. Stop on any mismatch; do not boot. Eject when supported.

## macOS workstation

Identify the destination with `diskutil list external physical` and `diskutil info /dev/diskN` (substitute the verified disk number). Check the exact byte capacity, logical sector size and the physical external device identity. Use a trusted raw disk-imaging utility that supports writing the full .img/.raw image and explicitly chooses a whole external disk; unmount its volumes before imaging. Never select the Mac's internal disk. For an experienced macOS user, after checking and unmounting the expendable target, the equivalent **destructive** command is:

```sh
diskutil unmountDisk /dev/diskN
sudo dd if=/private/qualified.img of=/dev/rdiskN bs=4m
sync
```

Replace diskN only after confirming the physical external destination. Wait for completion before readback.

```sh
diskutil unmountDisk /dev/diskN
sudo shasum -a 256 /dev/rdiskN
diskutil eject /dev/diskN
```

Each disk number is a placeholder for the independently verified destination. The second command reads the whole exact-geometry disk; compare against the recorded hash before ejecting. If a utility does not write or verify the complete raw image, do not use it for this project.

## Windows workstation

Use a trusted raw whole-disk imaging utility in image-write mode, not a tool that creates a Windows installer or changes GPT partitions. Identify the external device by model, serial and exact capacity. Verify the input SHA-256 (PowerShell: `Get-FileHash -Algorithm SHA256 -LiteralPath C:\\private\\qualified.img`). After writing, use a read/backup mode to copy the full target to a new raw file; verify the copied byte count and SHA-256 match the input. Do not initialize or format the disk when Windows prompts you. For any questionable device identity, use the Linux or macOS workflow instead.

For the maintainer's original Apple TV disk, the actual working bootloader and Windows installation remain frozen. Nothing here authorizes a physical write to that machine.
