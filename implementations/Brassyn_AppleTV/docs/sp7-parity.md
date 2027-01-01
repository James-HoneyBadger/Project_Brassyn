# SP7 parity — Brassyn_AppleTV

Target: the complete current Project:Brassyn SP7 compatibility and programming toolkit on first-generation Apple TV hardware, without changing the known-good NTATV/FreeLoader boot path or recovery baseline.

## Shared upstream baseline

- [SP7 source release and published checksums](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp7-20261224-licensing-correction)
- [SP5 reconstruction](../../../docs/INSTALL.md)
- [SP7 local build and installation](../../../docs/sp7/INSTALL.md)
- [SP7 qualification](../../../docs/sp7/QUALIFICATION.md)

The Apple TV implementation uses the root Project:Brassyn recipe, not a fork of its SP7 component source. The original SP7 release and Apple TV preview are immutable historical downloads. Obtain the documented five input archives and SP6 temporary telemetry probe independently; do not distribute the generated private ISO.

## Qualification matrix

| Gate | Status |
| --- | --- |
| Native Windows 2000 SP4 on original Apple TV, USB keyboard and mouse | Previously demonstrated |
| Historical offline SP7 toolkit cold boot and tests at 256 MiB QEMU | Passed on 2026-12-27, not physical Apple TV |
| Published SP7 source archive and reconstructed Apple TV NTFS baseline checksums | Revalidated 2027-01-01 |
| New disposable candidate: SP5 baseline plus complete SP7 integrated smoke test | Pending |
| Candidate shutdown/reboot, filesystem integrity, NTATV and hub-input regression | Pending |
| Physical separate-drive test with exact known-good boot path, recovery and both input devices | Pending |

A rebuilt guest image is not an installation authorization. Keep the original Apple TV disk, backup, rescue USB, earlier candidate images and all releases untouched.

## Safe build and test flow

1. Use a disposable x86 QA VM with 256 MiB, emulated IDE storage and no network. Use an independently verified Apple TV-derived working copy, never the original disk.
2. Confirm the SP4 desktop, installed build, input, disk integrity and reversible snapshot before changes.
3. Apply the documented SP5 reconstruction on the copy, then build the exact current SP7 source recipe, using the published input hashes and the separate temporary SP6 probe. The helper below simply delegates to the root build.
4. Attach the private ISO and run the SP7 installer once against a clean guest. Record the full log and `SP7_COMBINED_EXIT=0`, GNU 20/20, Lua 8/8, hardware API 14/14, Python/Perl/JavaScript and three driver lifecycle cycles.
5. Cleanly shut down, verify the image, restart and rerun portable-tool tests. Preserve the bootloader, USB and non-Windows partitions.
6. Review the results and rollback plan before any separately approved physical test on expendable media. Test the actual Apple TV display, same-hub keyboard/mouse, normal shutdown, restart, and representative toolkit tasks before claiming physical SP7 parity.

```sh
./tools/build-sp7-kit.sh /path/to/verified-inputs /path/to/sp6/build /path/to/new/private-sp7.iso
```
