# Use a physically replaced internal drive

This keeps the original drive intact and is the preferred method for future destructive installation experiments. No drive replacement is needed for the maintainer's existing Windows installation.

1. Confirm first-generation A1218 hardware, a compatible PATA drive/adapter, correct sector size and exact capacity. A nominal 160 GB label is not sufficient: compare the measured number of 512-byte logical sectors. Preserve the original disk unmodified.
2. If you want to retain the factory Apple content or an existing installation, [extract and verify the original disk](backup.md).
3. Build the offline two-OS candidate from owner-supplied inputs using [staging](staging.md). For an existing complete, qualified system image, independently verify its full digest and geometry.
4. Qualify the image in the emulator and require a hardware-approved release for the intended geometry. The current staging output is **not** a flash-ready fully installed two-OS image. An existing verified raw backup can be cloned to an exact-geometry replacement for recovery testing; that is not a newly installed system.
5. Attach only the blank/expendable replacement to the workstation with a compatible adapter. Follow [burn and readback](media.md) with the exact verified image. The write destroys all prior contents of the replacement drive.
6. Power off and unplug the Apple TV. Follow a model-specific hardware service/teardown guide; static precautions and correct PATA connector polarity matter. Never force an incompatible connector. Store the original drive safely; do not modify it.
7. First boot with independent rescue media available. Check the two-choice menu, keyboard and mouse, Windows desktop and Mellivora runtime, then test shutdown/restart and confirm no unexpected disk writes. If a gate fails, stop and physically restore the preserved original drive.

**Current limit:** physical Windows internal boot is demonstrated; the newly simplified dual-boot installation, 40 GB capacity and different replacement drive geometries are not yet qualified. Do not expand partitions or relocate GPT headers automatically. No generic replacement-drive image is distributed.
