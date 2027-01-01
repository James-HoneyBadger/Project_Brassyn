# Brassyn_V — Windows 7 on Raspberry Pi research

A separate, planned generation in James Temple's Project Brassyn family. Target: a lawfully supplied Windows 7 x86 guest running locally on an ARM-based Raspberry Pi, with Pi 5 as the initial candidate, subject to feasibility. No Windows 7 boot or compatibility is claimed. No Windows media, keys or binaries are included.

## Family

- Project:Brassyn: Windows 2000 SP7 x86 toolkit.
- Brassyn_AppleTV: native first-generation Apple TV.
- Brassyn_Jr: Windows 3.1 on ESP32.
- Brassyn_III: Windows 2000 on Raspberry Pi Zero 2 W, physically demonstrated.
- Brassyn_IV: Windows 2000 on Raspberry Pi 5, physical qualification pending.
- Brassyn_V: Windows 7 on Raspberry Pi, future feasibility research.

## Gates
1. Establish IV's physical Pi 5 boot, input, storage and working Windows 2000 baseline. Preserve all originals, working cards and golden releases.
2. Qualify whether the emulated CPU, paging, interrupt/timer, virtual storage, ACPI and display behavior can support a 32-bit Windows 7 guest; choose the implementation based on measured correctness and resource requirements.
3. Use a separate disposable guest and media; first reach boot/installer, then logon, desktop and simple application interaction. Measure performance instead of making predictions.

This directory is a public planning record only. No release, hardware writes or guest installation is implied. No Windows 7 functionality has been demonstrated.
