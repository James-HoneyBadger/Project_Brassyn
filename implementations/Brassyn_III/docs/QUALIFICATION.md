# Physical qualification — January 1, 2027

Engineering source baseline: `a2a774db6aa64aa176137811c4355a537c87133c` (P10). The public snapshot was exported from this private engineering revision; its public Git history begins with the source publication.

P10 ARM64 kernel SHA-256, as independently verified against the pre-boot payload:
`89a8e1ad92b52172c3f11d726d436ecc90f437bec09b64b5dfb3122c4df8e88e`.
The kernel is not included in the Git source tree. The exact matching binary is included in the [0.1.0 developer preview](https://github.com/James-HoneyBadger/Brassyn_AppleTVII/releases/tag/v0.1.0-preview). The release ZIP and corresponding-source archive were downloaded back from GitHub and checksum-verified January 1. This verifies artifact integrity; it is not a new physical qualification.

## Physical Raspberry Pi Zero 2 W results

| Test | Result |
|---|---|
| SeaBIOS / x86 bootloader | Observed |
| Windows 2000 NT graphical startup | Observed |
| Logon dialog and user profile loading | Observed |
| Interactive Explorer desktop, Start menu and cascading menus | Observed |
| Physical USB mouse movement and clicks | Observed |
| Explorer Games folder window | Observed |
| FreeCell launch, 52-card deal and multiple successful card moves | Observed |
| Hardware discovery | Observed; completion not confirmed |
| Full physical keyboard/hub qualification | Pending |
| Graceful shutdown, repeat cold boot and guest write persistence | Pending |
| Audio, networking, exhaustive stability and performance | Pending |

The photographs and video from the physical session establish visible progress and interaction. Initialization and rendering were unusually slow; no stopwatch benchmark or claim of general stability was made. An Invalid System Time warning appeared before the user profile loaded; RTC handling needs follow-up.

![FreeCell with four occupied free cells](images/freecell-on-pi-zero-2-w.jpg)

In prior ARM64 hardware proxy testing, P10 also passed a synthetic USB hub/keyboard/mouse movement, click and release probe; RTC status, double-fault, sparse high-LBA and FreeDOS regressions passed. These are proxy tests, distinct from the physical Windows session.
