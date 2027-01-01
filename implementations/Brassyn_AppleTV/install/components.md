# Components and owner-supplied material

## Project source and tools

| Component | Where to obtain it |
| --- | --- |
| HB_Boot / Honey Badger Computer | This repository; `make check` builds and validates the menu |
| Apple TV emulator | [emulator/](../emulator/README.md) |
| Mellivora/OS | [Apple TV experimental branch](https://github.com/HoneyBadgerUniverseLLC/Mellivora_OS/tree/experiment/apple-tv-1), with [Apple TV build notes](https://github.com/HoneyBadgerUniverseLLC/Mellivora_OS/tree/experiment/apple-tv-1/Experiment/AppleTV1) |
| Brassyn enhancements | [Project:Brassyn SP7 source recipe](../../../docs/sp7/INSTALL.md); [Apple TV parity gates](../docs/sp7-parity.md) |
| NTATV / FreeLoader | [NTATV upstream](https://github.com/DistroHopper39B/NTATV); use a compatible, verified release and preserve upstream licenses |
| Image and verification utilities | `tools/` in this repository |

The project sources and synthetic fixtures are available here. Mellivora and Brassyn have separate source histories; obtain them from the linked repositories rather than copying arbitrary binary releases. NTATV/FreeLoader is independently licensed; any bundled binary release requires exact license and corresponding-source review.

## What the owner supplies

- A compatible first-generation Apple TV and its own Apple loader/recovery files (including compatible `boot.efi` and boot configuration). No Apple firmware, stock system or recovery image is supplied.
- A lawfully licensed Windows 2000 Professional installation medium and key, compatible SP4 and the verified SP5 baseline and SP7 research toolkit from Project:Brassyn after isolated qualification. No Microsoft setup files, installed OS, system drivers or keys are supplied.
- A known-good separate rescue USB and enough private storage for complete raw disk backup(s) and candidates.
- For replacement, a compatible 2.5-inch PATA/IDE drive or independently qualified adapter, and a safe external disk reader. Capacity and sector geometry must match the image; a different geometry requires an explicitly rebuilt and qualified image.
- For USB, a separate expendable USB drive and known working recovery environment.

## Build input checklist

Record source commit, exact version, byte length and independently recorded SHA-256 for the Mellivora kernel and its matching live archive, NTATV loader, HFS+ loader volume, backup and any Windows partition image. Do not reuse payloads from unrelated builds or mix Apple TV guarded and BIOS kernel variants.

The guarded Mellivora source build is documented upstream in [handoff/README.md](https://github.com/HoneyBadgerUniverseLLC/Mellivora_OS/blob/experiment/apple-tv-1/Experiment/AppleTV1/boot/handoff/README.md). The existing command is:

```sh
make KERNEL_DEFINES=-DATV1_HANDOFF_PROBE=1 kernel.bin live.arc
```

That is a guarded entry check, not the complete resident runtime. Keep the gated G3 resident build and the matching live archive in a separate worktree; consult the current branch's resident build instructions and do not substitute a normal release or guard-only artifact.

For Windows, install from your own licensed media into an isolated owner-local NTATV-compatible test configuration, following NTATV's release instructions. Verify Windows completes Setup and boots independently before applying Brassyn enhancements. Follow the shared SP5 and SP7 recipes and the Apple TV parity gates on a disposable image; do not update the known-good physical disk in place. Preserve the original copy; never publish that private test disk.

See [third-party notices](../THIRD_PARTY_NOTICES.md) for licensing and exclusions.
