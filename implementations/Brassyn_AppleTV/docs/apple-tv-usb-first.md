# Apple TV 1: external USB recovery and original-drive extraction

## Choose the boot path

- **External USB (non-installing recovery/diagnostic path):** keep the enclosure closed and original internal disk unchanged. Boot HB_Boot from removable media. The Windows 2000 USB storage handoff is still experimental; the framebuffer desktop has passed a synthetic firmware emulator test, not physical USB boot.
- **Native internal boot (demonstrated on the owner's 160 GB hardware):** Windows 2000 reaches its desktop and accepts both keyboard and mouse through the shared hub. Mouse smoothness and physical FreeLoader menu navigation are still being qualified. See [current USB investigation](apple-tv-1-usb-companion-investigation.md). The existing internal installation is preserved in place, with no case opening, drive swap, repartitioning or reinstall. Keep verified backups; any internal data write requires explicit authorization. See [installation and preservation policy](installer.md). This path is independent of USB and never an automatic fallback. The existing candidate is pinned to 312581808 512-byte sectors (160 GB); 40 GB support is planned, not yet qualified. Do not use a 160 GB image on a 40 GB disk.
- No complete drive images, Apple boot files, Microsoft binaries, or user data are distributed. Supply your own legally obtained Windows 2000 media and Apple recovery files. Keep generated images private.

## External USB hardware preparation

Keep a working recovery USB separate from the expendable test USB. Do not use the internal installer image for the USB test. In this branch, the private `mach_kernel.nt-preflight` build performs the firmware-memory and IDE isolation check; it deliberately does not start Windows. Follow the removable-first-boot workflow in [physical.md](physical.md) with an owner-provided working HFS+ recovery volume and `tools/prepare_image.py`. For the exact selected loader, read back the boot volume and verify the generated recovery GPT and image SHA-256. Identify the USB device by size, model and bus before flashing it, and verify the written bytes. Never target an internal disk or another backup drive. Boot via the established Apple TV recovery USB procedure and photograph the complete preflight screen. Halt on any failed or blocked memory/IDE gate.

A real Windows USB launch needs both a loader-side USB block transport and a Windows boot-start USB storage stack that retains access to the system volume after handoff. Keep IDE disabled for the external path; fail closed if USB storage or the firmware memory map is unsuitable. Do not fall back to internal PATA. The current private IDE build cannot be used for this: in a QEMU test with the production Windows volume attached solely as high-speed USB mass storage and no IDE disk, it displayed INTERNAL DISK REJECTED and reported zero guest block writes. The existing Windows volume includes USB INF files but does not contain usbstor.sys in WINNT/system32/drivers; verify required host-controller, hub and storage files and boot-start service registration from the owner's media before constructing a USB-specific volume. Do not claim a physical desktop until verified on hardware.

## Optional original-drive extraction, without opening the Apple TV

This is a backup procedure, not an installation. Use a known working Linux rescue USB, boot to its RAM-based shell, and leave the internal disk unmounted. Run these read-only commands on that shell:

```sh
cat /proc/mounts
cat /proc/swaps
cat /proc/partitions
cat /sys/block/sda/device/model
cat /sys/block/sda/size
cat /proc/diskstats
```

Here `sda` is an example only. Identify the internal disk from its model and capacity, distinguish it from the USB rescue stick, and substitute the verified name below. Stop if any internal partition is mounted or used as swap. A 160 GB HM160JC example reports 312581808 sectors; a 40 GB unit requires its own measured size. Multiply the sector count from sysfs by 512 to obtain the expected byte count. A raw backup needs at least that much free destination space.

On a trusted, isolated LAN, start a listener on the receiving Mac/Linux workstation. Use a new, private directory on a drive with sufficient free space:

```sh
umask 077
mkdir -p atv-original-backup
cd atv-original-backup
set -C
nc -l 9000 > AppleTV1-original.raw.partial
```

If the local netcat requires `nc -l -p 9000`, use that syntax instead. In the rescue shell, replace WORKSTATION_IP and the source device after checking identity. The command reads from the internal disk; there is no `of=/dev/...` operation.

```sh
dd if=/dev/sda bs=1M | nc -w 30 WORKSTATION_IP 9000
```

Wait for the transfer to finish. For initial failures, retain the partial file separately and retry into a new filename. Check the receiving file byte count with `wc -c < AppleTV1-original.raw.partial` against the exact measured capacity, and independently hash the disk in the rescue shell (SHA-256 if available, otherwise MD5):

```sh
dd if=/dev/sda bs=1M | md5sum
cat /proc/diskstats
```

On the workstation compare the matching digest (`md5 -q FILE` on macOS or `md5sum FILE` on Linux; prefer SHA-256 at both ends if available). Check that dd finished without read errors, the internal write counters did not increase, and the complete digest matches. Record source model, sector count, digest and date. Only then rename the partial file to a final name, calculate and save its SHA-256 (`shasum -a 256 FILE` on macOS or `sha256sum FILE` on Linux), and make it read-only. Keep a second copy if possible. Netcat is not encrypted; do not use it across an untrusted network. An extraction represents the disk's **current** state, not necessarily factory contents. Never share the extracted image.

A previously verified owner-local backup is not automatically replaced by any new extraction. No restore or repartitioning is part of this procedure.
