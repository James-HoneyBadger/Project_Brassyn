# Vega I hardware qualification — 2026-12-29

Observed in photographs supplied directly by the board operator. No automated benchmark or formal endurance qualification implied.

| Test | Outcome |
| --- | --- |
| Physical ESP32 launcher / SD recognition | Pass |
| Original custom 512-byte boot probe | Pass |
| MS-DOS 6.22 boot | Pass, initially intermittent |
| DOS file creation and same-session readback | Pass |
| HIMEM, XMS / DOS HIGH | Pass on subsequent normal boot |
| Windows 3.1 Standard Mode splash / loaded Program Manager | Pass |
| Control Panel / mouse interaction | Pass |
| Solitaire game and visible score | Pass |
| Cold-boot repeatability, long endurance, audio, Windows file persistence | Not qualified |
| Wolfenstein 3D | Not covered by this release's documented qualification |

The public kit includes no proprietary guest images. Two photographs of the actual board appear in the [README](../README.md). This record is not an independently instrumented performance measurement.

## January 1, 2027 release verification

The [0.1.0 developer preview](https://github.com/James-HoneyBadger/Brassyn-Jr/releases/tag/v0.1.0-preview) contains the exact 998,608-byte demonstrated app firmware. The uploaded firmware kit and corresponding-source archive were downloaded and their published SHA-256 checksums passed. This confirms distribution integrity, not a fresh-board installation or a repeat physical test. The full-device installation and cold-boot/endurance gates remain open.
