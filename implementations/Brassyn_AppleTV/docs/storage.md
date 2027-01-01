# HB_Boot read-only storage research

> Historical laboratory record. Earlier pending or failed results refer to their recorded test dates, not the current release. See [current validation and physical status](validation.md) and the [public source preview](../README.md). Original hardware and private engineering material remain protected.

> Historical research record. The current project is Honey Badger Computer, a two-OS system. See [current status](validation.md) and [installation policy](installer.md); this record is not deployment guidance.

This document describes the HBBOOT1 inspection-only variant. The separate
HBBOOT2 full verification / native transfer variant is documented in
[native handoff research](handoff.md).

## Scope

`mach_kernel.storage-qemu` is a separate emulator-only build with the
existing PIIX UHCI gate and loader-owned DMA checks. It recognizes
one direct-root full-speed single-interface USB mass-storage device
(SCSI transparent subclass, Bulk-Only Transport, one 64-byte bulk IN
and OUT endpoint). No storage code is linked into the physical image.
Storage behind hubs, EHCI, internal ATA, arbitrary devices and
filesystem access are not supported.

The only SCSI commands generated are READ CAPACITY(10) (512-byte
sector media only, 32-bit LBA) and READ(10) for one bounded sector.
The OUT transfer is exactly the 31-byte command wrapper, never a
data-OUT stage. The data and CSW stages are IN. Short transfers,
timeouts, stalls, failed status, bad tag/residue or unsafe capacity
stop the reader. No retry or reset recovery on a failed pipe; reconnect
is required. More than one recognized storage device invalidates
displayed catalog results. Removing a device clears its results.

## Test-only HBBOOT1 catalog

Synthetic standalone payload disk, not a GPT/MBR, recovery partition,
HFS+ or FAT filesystem. Its first sector is an explicitly tagged catalog;
ordinary media are not searched. A future storage version needs a bounded
partition/filesystem reader for a real disposable Apple recovery device.

Little-endian format (one 512-byte sector at LBA 0):

| Offset | Field |
| --- | --- |
| 0 | Eight-byte magic, HBBOOT1 followed by NUL |
| 8 | uint32 version = 1 |
| 12 | uint32 number of records (1–4) |
| 16 | IEEE CRC-32 of complete sector, field zeroed |
| 20–31 | Reserved zero |
| 32 | Up to four 32-byte records, unused tail zero |

Record: eight uint32 values: target ID, primary LBA, primary byte size,
CRC-32 of first primary sector, auxiliary LBA, auxiliary byte size,
CRC-32 of first auxiliary sector, reserved zero. Target IDs 1–4 are
Mellivora, Vega, HB BASIC, and Brassyn respectively. Only Mellivora
requires an auxiliary extent (MVAR archive). All extents must start
after LBA 0, be nonempty, nonoverlapping and fit inside reported media.
Limits are 4 MiB guarded kernel, 12 MiB archive, and 16 MiB for other
primary images.

At most six sectors are requested: the catalog and up to five
payload header sectors. Header CRCs detect accidental corruption,
**not authenticity or full-image integrity**. The inspector does not
copy executable contents into target memory or jump. The UI never
labels a target bootable. In particular:

- Mellivora: guarded entry signature and MVAR magic/count, not complete
  archive checksum or matching embedded kernel validation yet.
- Vega: static i386 Mach-O segment/thread/section envelope, not complete
  code or relocation validation.
- HB BASIC: same proposed static envelope, pending actual interpreter ABI.
- Brassyn: bounded i386 Mach-O candidate classification only, pending
  actual NTATV integration. A valid header does not identify FreeLoader.
- Stock Apple TV: physical removal/restart fallback only.

Generated fixture payloads are **not real OS images** and are never
executed. No proprietary Apple or Windows binaries are distributed.
The existing physical boot candidate and original disk remain untouched.

## References

- [USB Mass Storage Bulk-Only Transport 1.0](https://www.usb.org/sites/default/files/usbmassbulk_10.pdf)
- [Apple Mach-O load command structures](https://github.com/apple-oss-distributions/xnu/blob/main/EXTERNAL_HEADERS/mach-o/loader.h)
- [NTATV project](https://distrohopper39b.com/ntatv/)
