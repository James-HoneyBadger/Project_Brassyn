# HB Brassyn / Apple TV (first generation)

**Experimental, native 32-bit Windows 2000 target.** This branch is separate from all released Brassyn milestones and from Mellivora's Apple TV branch. No Apple TV firmware, original drive, or production VM is modified by the staging tools.

> Historical December 26 staging experiment. Native Windows 2000 later reached the desktop on the physical Apple TV. For current installation boundaries, qualification and the downloadable public source, see [Brassyn Sr](https://github.com/James-HoneyBadger/Brassyn-Sr). The historical staging tools below are not a complete deployment recipe.

## Status at the December 26 checkpoint

- NTATV v1.1 published utility ISO: verified SHA-256.
- A fresh sparse 15 GiB raw image was constructed on the Debian test host. Primary partition 1 is reserved for Windows; partition 2 is a 64 MiB FAT32 BOOT volume containing the upstream EFI/FreeLoader files.
- Verified the MBR entries, FAT32 payload hashes, exact partition readback, matching BPB hidden-sector offset, and backup FAT32 boot sector. QEMU recognizes the image as raw.
- A separate install copy was made; an owner-provided English Windows 2000 Professional SP4 ISO was verified and attached read-only. Text-mode Setup recognized C: (15,295 MiB) and D: (64 MiB FAT32 BOOT), formatted C: to NTFS, copied files and rebooted. An original VM-only MBR chainloader fixed the blank MBR bootstrap while preserving the Windows disk signature and partition table. Graphical Setup completed device detection and reached the product-key screen. Setup is paused for owner-supplied valid license key entry; **At this checkpoint, Windows installation and NTATV guest-driver integration were not yet complete.** Native Apple TV boot and physical device support had not yet been tested.
- No original Apple TV disk, USB rescue stick, or physical block device was written. The source-only branch contains no Microsoft media, acquired binaries, or disk image.

## Prerequisites

1. Apple TV 1,1 (A1218); original internal drive backed up and retained separately.
2. A separate compatible 2.5-inch PATA/IDE drive of at least 15 GiB for an eventual hardware experiment. Do not use the original drive.
3. Legitimately acquired English Windows 2000 Professional SP4 installation media, supplied locally.
4. Linux x86 test host, Python 3, 7-Zip, mtools, QEMU with KVM. Keep the guest offline.
5. [NTATV v1.1](https://github.com/DistroHopper39B/NTATV/releases/tag/v1.1) driver/utilities ISO:
   - Asset: `ntatv_drivers_and_utils-1.1-v2.iso`
   - Size: 234598400 bytes
   - SHA-256: `bfabc3b50b048594aa3ea0f927352767d7a5c51ed2d35da1fd2374eac82719ed`

Never distribute a locally assembled Windows disk or the external media with the branch.

## Phase 1: prepare the staging image

Use a private working directory, not a block device:

```sh
mkdir -p work/images
python3 experiments/apple-tv-1/prepare-image.py \
  /path/to/ntatv_drivers_and_utils-1.1-v2.iso \
  work/images/windows2000-ntatv-v1.1-STAGED.img
```

The script refuses an existing output and checks the pinned ISO, copies the upstream BOOT files (omitting Finder metadata), verifies each file read back from FAT32, and validates the FAT32 BPB and its backup sector, and reads back the MBR/partition from the final image. This is a staging layout, not a flashable Windows installation: an MBR boot code and Windows filesystem are still needed. Partition 1 starts at LBA 2048; partition 2 starts at LBA 31326208. Both are primary partitions.

## Historical phase 2: install a stock baseline

Follow the upstream [NTATV guide](https://distrohopper39b.com/ntatv/guide.html), using the same v1.1 media throughout. Preserve the staged image and work on a **copy**. In the VM, use ACPI/IDE and a UHCI controller, and no network. Install Windows to the first partition only, preserving the BOOT partition. If Setup changes the partition table, revalidate it against the intended layout before proceeding. Set a local administrator password and disable automatic login to make initial USB enumeration more reliable. Use the source media supplied by the owner; do not fetch or distribute operating system or key material.

The updated upstream guide supports QEMU for Windows 2000; if Setup stalls, use its `-win2k-hack` troubleshooting guidance. If using VirtualBox instead, follow the specific Windows 2000 HAL procedure (HALAACPI, not HALACPI) in the upstream guide.

### Acer installer procedure

Use a private copy of the stage image and the licensed local Windows media. Launch with
`bash launch-install.sh /path/to/windows2000-ntatv-v1.1-INSTALL.img /path/to/windows2000.iso /path/to/ntatv_drivers_and_utils-1.1-v2.iso /path/to/work/logs`.
This keeps the virtual network disabled and both CD images read-only. The installer starts from CD when a key is pressed at the SeaBIOS prompt. QMP is a local Unix socket rather than a network service. The helper `vmctl.py` can be copied into the private work directory above `logs/` to send ordinary setup keystrokes, inspect status and capture the guest frame. Never supply passwords or license keys on process command lines.

On this prepartitioned layout, Windows 2000 Setup installed a valid NTFS volume bootstrap but left the first 440 bytes of the MBR blank. After text-mode Setup completed and the VM was stopped, the following remedied the **BIOS VM** boot only:

```sh
nasm -f bin bios-stage0.asm -o bios-stage0.bin
python3 apply-vm-mbr.py /path/to/windows2000-ntatv-v1.1-INSTALL.img bios-stage0.bin
```

The patcher refuses a nonblank MBR, verifies the expected geometry and NTFS VBR, backs up the original sector to a new file, and changes only bytes 0–439. Never run it against a physical drive. This exact repair successfully reached Windows 2000 graphical Setup. Relaunch with `HB_ATV_BOOT_ORDER=c` to boot from the hard disk directly; remove only a verified stale QMP socket after its VM is stopped. The small chainloader is not needed by Apple's firmware, which uses NTATV's EFI/FreeLoader path.

After setup:

1. Attach the pinned NTATV utility ISO. Apply DiskAndVideoFix.reg and install the supplied v1.0.2 GenericFramebuffer driver per upstream instructions.
2. Copy `freeldr_Windows2000.ini` to C:\\freeldr.ini; verify the WINNT system path, boot partition files, and driver folder.
3. Shut down the VM, then validate the file-backed image offline. Keep a rollback copy of the stock installation.
4. Confirm the first partition is usable, the BOOT FAT32 files and MBR remain intact, and record the image hash. This is not proof that Apple TV hardware will boot.
5. Only after the original Apple TV installation is backed up and a **separate** spare internal disk is available, obtain permission for a hardware boot test.

## Historical phase 3: planned NTATV hardware checks

- First boot: framebuffer HDMI, local login, USB keyboard/mouse, and IDE access.
- Check 256 MiB RAM behavior, RTL8139 Ethernet on isolated LAN, optical audio, and repeated cold boots.
- Optionally qualify the NVIDIA driver after framebuffer baseline. TurboCache can consume substantial system RAM and has no verified Windows 2000 disable workaround. Firmware USB rescue boot is not equivalent to native Windows USB boot.
- Known upstream limitations: HDMI audio and IR remote unsupported; analog audio very quiet; Windows 2000 software restart unavailable; safe mode not reliable. Use normal shutdown then power cycle as needed. Never power-cycle while filesystem operations are active.
- Keep the obsolete operating system off the public internet.

## Historical phase 4: Brassyn integration

Work on a new copy of the working stock image. Introduce the separately acquired, licensed compatibility updates and extended kernel incrementally, running boot and stability checks between changes. Use the documented SP7 source-only toolkit only with separately qualified hardware and a disposable copy. See the [current public Brassyn Sr preview](https://github.com/James-HoneyBadger/Brassyn-Sr/releases/tag/v0.1.0-preview) for the actual distribution and remaining physical deployment gates.

Sources: [NTATV project status](https://distrohopper39b.com/ntatv/), [installation guide](https://distrohopper39b.com/ntatv/guide.html), [v1.1 release](https://github.com/DistroHopper39B/NTATV/releases/tag/v1.1).
