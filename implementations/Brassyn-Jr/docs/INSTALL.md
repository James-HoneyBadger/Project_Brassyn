# Brassyn Jr 0.1.0 — physical ESP32 developer preview

**LilyGO TTGO VGA32 v1.4 / ESP32-PICO-D4 rev 1.1 reference only.**
This is the exact 998,608-byte emulator application binary used during the physical DOS 6.22 / Windows 3.1 / Solitaire demonstration. It is a bare-metal-style local emulator firmware, not a native x86 processor or Windows clone. It includes the GPL-licensed FabGL2 emulator and its built-in BIOS; it does not include a Windows or DOS guest. The companion corresponding-source archive provides emulator code, configuration and build materials, with exact pinned ESP-IDF source links.

## Important: app-only firmware, not a full-device image
Back up your own board first. This reference uses an existing compatible ESP-IDF 6.1 bootloader and partition layout. Confirm ESP32 chip revision, 4 MiB flash, DIO/40 MHz, PSRAM configuration, and the installed factory app partition at 0x10000 with 1500 KiB capacity, before considering an app update. Do not apply the app binary to an arbitrary board or overwrite its bootloader, partition table, NVS, flash backups or any working firmware. A fresh device's full install procedure is not qualified. If you have a matching verified reference layout, use your standard ESP-IDF app-only flashing method for that board; do not use a whole-device erase or flash command.
Use a spare MBR/FAT32 SD card and copy the contents of sd/ into its root. Select the original 286 diagnostic probe from the launcher first; the generated vega286.img contains only project-owned synthetic code. It is not Windows or MS-DOS. The other launcher entries require user-supplied legally acquired raw disk images, named according to mconfs.txt. Use the tested 64/16/63 geometry, VGA and 286 Standard Mode; Windows 3.1 starts with WIN /S.
The initial DOS boot was intermittently slow; cold-boot repeatability, endurance and broad hardware compatibility remain unqualified. No universal flashing guarantee is implied. Source and documentation at https://github.com/James-HoneyBadger/Brassyn-Jr.

## Download and verify

[Download the preview ZIP, corresponding-source archive and SHA256SUMS](https://github.com/James-HoneyBadger/Brassyn-Jr/releases/tag/v0.1.0-preview). Save the assets together and verify the manifest with `sha256sum -c SHA256SUMS` (Linux) or `shasum -a 256 -c SHA256SUMS` (macOS). Extract the preview ZIP; paths in this guide are relative to the extracted kit. The release assets were downloaded from GitHub and checksum-verified on January 1, 2027. The guest operating system is not included.
