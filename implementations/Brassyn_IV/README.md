# Brassyn_AppleTVV — Raspberry Pi 5 bare-metal x86 research

Brassyn IV carries the bare-metal x86 approach of [Brassyn III](../Brassyn_III/) to Raspberry Pi 5. The intended guest is Windows 2000. Windows 7 research is separate in [Brassyn V](../Brassyn_V/).

**Status:** Pi 5 P0 ARM64 diagnostic kernel compiled; boot-media image packaging and file readback passed. Physical Pi 5 boot, HDMI/UART, memory, USB, storage and Windows guest operation remain unqualified. There is no release or downloadable guest image.

## Build the P0 platform probe

The included source derives from the published III baseline, with IV-specific code in `firmware/iv-p0/` and `scripts/build-iv-p0.sh`. Use a separate empty build directory, an AArch64 bare-metal toolchain, and Circle revision `20bc3101116de089a9a6deb6d5d909725cbf26be`. The script requires the pinned Circle checkout and an isolated `HB_JOB_DIR`; it only produces build outputs, not physical disk writes.

```sh
mkdir -p /path/to/empty-iv-build
HB_JOB_DIR=/path/to/empty-iv-build bash scripts/build-iv-p0.sh /path/to/pinned/circle
```

See [P0 evidence](docs/QUALIFICATION.md). Earlier III routines are inherited research, not qualified for IV. Preserve all existing physical cards and releases. Use licensed Windows media supplied by the owner; no Microsoft binaries or ROMs are distributed.

## Next milestones

1. Physical Pi 5 P0 display and memory probe.
2. USB input, timer/RTC and storage.
3. Port the existing x86 interpreter, boot DOS and run synthetic regressions.
4. Windows 2000 desktop, clean reboot, saved-file persistence and application testing.
5. Profile and improve performance only after correctness is established.

Licensing: [GPL-3.0-or-later](LICENSE) and [upstream licenses](LICENSES/).
