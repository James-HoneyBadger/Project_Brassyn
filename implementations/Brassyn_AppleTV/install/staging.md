# Create the offline internal candidate

The tools here prepare locally generated images without opening a physical block device. They do not yet produce a complete, hardware-approved Windows+Mellivora installer.

## 1. Verify source and components

Follow [backup](backup.md) to prepare the directory containing `VERIFIED.json`, `chunks.jsonl` and the exact raw backup. The current factory-layout planner expects EFI, Recovery, OSBoot and Media in that order. Other existing layouts need manual review; do not try to run the factory planner on the working Windows disk.

Collect the following into a private folder: a 64 MiB proven HFS+ boot volume and its SHA-256, a matching Apple TV Mellivora kernel and live archive, a compatible NTATV loader, and a separate owner-local Windows installation image. Record exact component hashes in `pins.json`:

```json
{
  "kernel": "EXPECTED_KERNEL_SHA256",
  "archive": "EXPECTED_ARCHIVE_SHA256",
  "ntatv": "EXPECTED_NTATV_SHA256"
}
```

Replace all placeholders with independently verified SHA-256 values. Dependencies are in [components](components.md).

## 2. Stage the two target payloads and HBFS

```sh
make build/test_payload
python3 tools/multiboot_stage.py \
  --kernel /private/kernel.bin --archive /private/live.arc \
  --include-brassyn --ntatv /private/ntatv.macho \
  --pins /private/pins.json --mellivora /private/Mellivora_OS \
  --validator build/test_payload --output /private/hbc-stage
```

The output directory must not already exist. It contains the checked HBBOOT2 catalog (IDs 1 and 4), a 512 MiB HBFS image and stage metadata. The loader record is not a Windows installation. Omit `--include-brassyn`/NTATV and its pin only for a diagnostic Mellivora-only stage.

## 3. Assemble a new candidate file

```sh
python3 tools/multiboot_stage.py assemble \
  /private/atv-backup /private/hbc-boot.hfs /private/hbc-stage \
  /private/hbc-candidate.img --boot-sha256 BOOT_VOLUME_SHA256 \
  --validator build/test_payload --mellivora /private/Mellivora_OS
```

The tool preserves EFI and Recovery extents in the candidate, prepares OSBoot and places the catalog and HBFS. It writes a new regular file and reports `OFFLINE_MULTIBOOT_DATA_ONLY`. It does **not** merge a bootable Windows partition or construct the final hybrid GPT/MBR. Do not flash it. The bootstrap tool is similarly only a bootstrap experiment.

## 4. Windows integration and final preflight

A completed owner-local Windows installation must be integrated with both GPT copies, hybrid MBR, NTATV FAT32 and NTFS extents, boot sector offsets, disk signature, registry mappings and FreeLoader partition enumeration consistent. Research helpers `tools/windows_layout.py`, `tools/ntatv_mapping.py`, and `tools/ntatv_registry.py` support isolated components of this job, not a turnkey assembler.

The independent final preflight expects a complete profile/layout manifest from the intended, verified assembly: image_bytes, include_brassyn, ordered partitions, MBR SHA-256, and SHA-256 of each allocated partition.

```sh
python3 tools/installer_preflight.py /private/completed-candidate.img /private/expected-layout.json
```

Success means `OFFLINE_EXTENTS_VERIFIED_NOT_INSTALL_READY`. No physical boot or installation is implied. The partial image from step 3 does not satisfy the final Brassyn profile. Do not fabricate a manifest around an unqualified candidate. Before any release, require an exact tested build, hardware qualification and recovery/restore procedure for each promised route. The private working Windows baseline must remain available throughout.
