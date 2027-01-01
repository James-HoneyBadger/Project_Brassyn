# Native handoff

The two supported product targets are Mellivora/OS and Windows 2000 Brassyn. The guarded handoff and internal-menu test builds run in the emulator; no new physical bootloader is qualified for deployment.

## HBBOOT2 catalog

A synthetic USB catalog starts at LBA 0; the internal test catalog is partition-relative. It uses 512-byte sectors, little-endian fields, version and count at offsets 8 and 12, IEEE CRC32 at 16 (field zeroed), then reserved zeroes through byte 31. Up to four 88-byte records start at byte 32.

| Record offset | Field |
| --- | --- |
| 0 | Target ID: 1 = Mellivora, 4 = Brassyn; legacy IDs 2 and 3 are reserved |
| 4–43 | Primary LBA, exact length, SHA-256 |
| 44–83 | Auxiliary extent in the same format, required for Mellivora only |
| 84–87 | Reserved zero |

New dual-OS catalogs must have exactly IDs 1 and 4. Diagnostic Mellivora-only staging has just ID 1. Extents must be nonempty where required, bounded, disjoint and valid for reported capacity. Before supported transfer, the catalog and exact staged payload bytes are revalidated in checked scratch memory; format or digest failure blocks transfer. A catalog digest does not authenticate its publisher.

## Mellivora/OS

Validate the guarded kernel and MVAR archive, archive integrity and matching embedded kernel. The guarded IA-32 transfer uses a checked memory map and trampoline; it places kernel at 1 MiB, archive at 8 MiB and boot information at 0x7F0000. The guard fixture verifies entry and acknowledgment. Independent resident runtime and persistence tests remain research; physical internal dual boot is not established by these fixtures.

## Windows 2000 Brassyn

The NTATV adapter verifies the mapped-PE Mach-O envelope, PE32 layout, entry and segment bounds; stages the segment at 0x110000, zero-fills the memory-only tail, and passes Apple boot arguments in EAX. The isolated QEMU fixture checks the instruction entry boundary, not a complete Windows installation. The separately maintained owner-local internal configuration has independently reached the native Windows desktop on hardware.

## Test and deployment limits

Run `make check`, `make emulator-test` and `make internal-menu-emulator-test` on Acer. Synthetic fixture failure cases must fail closed. The stock loader, EFI/boot partitions and actual Windows disk are not test media. Do not use emulator image outputs on the physical Apple TV. See [validation](validation.md) and [installation policy](installer.md).
