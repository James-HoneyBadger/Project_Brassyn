# Windows 2000 framebuffer and separate-drive candidate

> Historical laboratory record. Earlier pending or failed results refer to their recorded test dates, not the current release. See [current validation and physical status](validation.md) and the [public source preview](../README.md). Original hardware and private engineering material remain protected.

> Historical research record. The current project is Honey Badger Computer, a two-OS system. See [current status](validation.md) and [installation policy](installer.md); this record is not deployment guidance.

2026-12-27 — Apple TV 1 experimental branch. The actual Apple TV Windows desktop is not qualified.

## Fault isolation

A fresh timer-aligned QEMU replay hit the kernel's exported KeBugCheckEx
entry. The stack contained bugcheck 0x0000007B (INACCESSIBLE_BOOT_DEVICE),
parameter 2 0xC0000034 (object name not found) and an ArcName path.
The subsequent exception at address 0x00000001 belongs to the bugcheck
failure path; it is not evidence of an HDMI miniport fault. The captured
Apple ACPI tables describe hardware different from QEMU's PIIX PCI
controller. The installed lab volume includes boot-start ATAPI, Intel IDE
and PCI IDE services and an ICH7 27DF PCI IDE mapping; the captured-table
replay still does not establish physical storage compatibility.

## Production framebuffer evidence

`drivers/nt2000/hbfb.c` is an original fixed-mode Windows 2000 SP4 video
miniport candidate. It maps the Apple TV handoff's 1280x720, 5120-byte
pitch, 32-bit framebuffer at 0x10028000. It does not implement general
GPU modesetting. The private physical loader enforces those exact
video parameters before the native handoff.

Acer rebuilt the non-trace binary byte-for-byte (SHA-256
fa2d71f9b3e89f3bc9a8bacc80083347d53a37273b8dc368fcc4e7f0cb0ceac8).
The non-trace binary was installed into a separate full NTFS lab volume,
read back, and checked with read-only ntfsfix. Earlier sparse metadata-only
fixtures are NOT boot volumes and were excluded; the kernel, HAL, ATAPI
and Explorer files in the full candidate were read back with nonzero PE
contents.

Two separate 256 MiB-class QEMU runs used that exact non-trace volume,
the synthetic firmware control, an isolated snapshot, no network and no
physical disk. The first reached the Win2K Professional logon dialog in
the 1280x720 EFI-style framebuffer, independent of VGA. The second
demonstrated a focus redraw after Tab, a successful local interactive
login, and the displayed Explorer desktop with taskbar, icons, pointer
and Getting Started window. Neither reset or triple-faulted, and QCOW2
integrity checks passed. The production framebuffer proof does not
qualify captured-ACPI boot, native PCI, physical EFI or HDMI hardware.

## Separate-drive image

The private candidate was assembled as a new regular-file clone of an
independently verified earlier rehearsal. It has exactly 312581808
512-byte sectors (160041885696 bytes). The verified production NTFS
source hash is
e4c2714b60b0a46711dab8460eb9b1fba55c3d07049f78347a0b5fa524d98615.
The physical native-IDE loader hash is
e8569e11c44681a31edef29c36b910800191fa59ecd238a7317d55c413dbdc4d.
The source loader is an existing private experiment, not the QEMU loader
and not a release binary.

A writable HFS+ mount was unavailable. The offline tool
`tools/replace_hfs_kernel.py` located the exact old same-length kernel
in its single HFS+ catalog extent, checked the blessed CoreServices and
boot.efi IDs plus boot plist, modified only that extent in a NEW file,
and verified catalog and byte readback. Raw OSBoot SHA-256:
67601307e37abfd5473ae56d9244e6104f49e9de03d7f4ac7d1e03ba5e3fee4f.
The OS-level fsck_hfs could not examine the unmounted regular image;
a separate physical HFS+ mount/startup check remains outstanding.

`tools/refresh_test_drive_image.py` verified the old clone and new
pinned sources before staging only OSBoot and the NTFS extent.
Independent readback verified the unchanged hybrid MBR, both GPT copies,
and all seven allocated partition digests. It rejected QEMU-only
markers and the result is explicitly
OFFLINE_EXTENTS_VERIFIED_NOT_INSTALL_READY. The output was made
read-only. No original disk, old rehearsal, or original-drive backup
was modified and no device was flashed.

## Physical test gates

Only use a separately identified expendable PATA drive with the exact
312581808-sector geometry; the current loader rejects other geometries.
Disconnect the stock drive before any Windows boot or drive writes.
Confirm the physical replacement drive identity and its geometry,
verify the candidate pins, and test the native boot menu and 720p mode
before selecting Windows. The next physical failure screen, if any,
is the evidence needed to distinguish native ICH7 boot storage from
the emulator's captured-ACPI failure. Keep all Windows images, firmware
and screenshots private. No private binary or disk is in this commit.
