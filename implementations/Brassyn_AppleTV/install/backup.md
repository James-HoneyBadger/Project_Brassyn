# Original disk extraction and recovery

A complete backup is optional if you only want to experiment from USB and never need the original internal content; it is a **mandatory prerequisite** for any internal-disk installation or migration. Backups must remain private. When a machine is already running Honey Badger Computer, this procedure captures its current disk, not a factory-original image.

## Without opening the case

Use a known working Linux rescue USB (for example the owner's existing Penbuntu setup) and separate receiving computer. Boot into the rescue environment; confirm no internal partition is mounted or used as swap, and record exact physical drive model, capacity and disk counters.

Follow the [read-only original-drive extraction procedure](../docs/apple-tv-usb-first.md#optional-original-drive-extraction-without-opening-the-apple-tv) to stream the full block device to a private .raw file on a trusted isolated wired network. Confirm the read completed, measure exact byte count, independently hash the original disk before leaving the rescue shell and verify no internal write counters increased. Do not use the drive from a running Windows session or copy only mounted files.

## With a physical disk reader

Power off and unplug the Apple TV before removing the drive. A compatible external PATA reader or adapter can read the original drive from the workstation. Keep automount disabled and preferably use a hardware write blocker. Identify the physical source by model, serial and exact capacity. Use a whole-disk imaging utility in **read/backup mode**, capturing every sector to a new .raw file. Do not choose restore/write. For an unfamiliar device, consult the reader's documentation before connecting.

## Seal and validate a backup

Create a new private directory containing the exact completed image, e.g. `/private/atv-backup/original.raw`. Calculate the source digest independently from the actual drive; a digest calculated only after copying does not establish transfer correctness.

```sh
python3 tools/installation_kit.py backup-manifest /private/atv-backup/original.raw \
  --source-bytes MEASURED_BYTE_COUNT --source-sha256 SOURCE_SHA256
```

Replace the capitalized placeholders with independently measured values. Legacy rescue systems with MD5 only can use `--source-md5 SOURCE_MD5` as a transfer comparison; SHA-256 is always recorded for the resulting image. The verifier checks size, hash, primary and backup GPT and writes the chunk manifest and completion record. Keep the original raw file read-only and make a second backup copy. A failed or partial acquisition is never a verified source.

## Extract owner-local Apple volumes

```sh
python3 tools/installation_kit.py extract-partition /private/atv-backup Recovery /private/recovery.raw
python3 tools/installation_kit.py extract-partition /private/atv-backup OSBoot /private/osboot.raw
```

These commands extract exactly the validated GPT slice into new regular files with SHA-256 readback. Actual factory partition sizes differ; extracting a volume does **not** make it the 64 MiB prepared HFS+ loader volume required by the USB/installer builders. Follow the [USB guide](usb.md) for the latter. Original Apple contents stay owner-local.

## Restoration

Retain two verified backup copies. Restoring a raw backup to the **same exact disk geometry** destroys the destination contents and must be separately approved. To restore the original stock disk, use a backup captured before experimentation; a later image restores that later state. Follow [media write and readback](media.md) using the verified raw backup, not an offline research candidate. Recheck the checksum and both GPT copies before booting. A restoration is not a Honey Badger Computer installation.

Do not restore to the maintainer's working Apple TV without explicit authorization.
