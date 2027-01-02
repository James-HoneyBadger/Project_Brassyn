# P10 build and hardware qualification — January 1, 2027

Engineering source baseline: `a2a774db6aa64aa176137811c4355a537c87133c` (P10). The standalone Brassyn_III repository preserves the original public snapshot.

P10 ARM64 kernel SHA-256, as independently verified against the pre-boot payload:
`89a8e1ad92b52172c3f11d726d436ecc90f437bec09b64b5dfb3122c4df8e88e`.
The kernel is not included in the Git source tree. The exact matching binary is included in the [0.1.0 developer preview](https://github.com/James-HoneyBadger/Brassyn_III/releases/tag/v0.1.0-preview). The release ZIP and corresponding-source archive were downloaded back from GitHub and checksum-verified January 1. This verifies artifact integrity; it is not a new physical qualification.

## Reproducible P10 builds

In the standalone repository on January 1, 2027, we ran `bash scripts/build-p10.sh` in two fresh checkouts with the changes published in [09d053b](https://github.com/James-HoneyBadger/Brassyn_III/commit/09d053b6c6dd0f319b8b71479307dd97ac1c1c92). Each build fetched the [pinned dependencies](UPSTREAM.md) and used GCC 16.1.0 for both `aarch64-elf` and `i686-elf`, with GNU Binutils 2.46.0.20260210.

| Build host | Preview kernel | Output checksums |
|---|---|---|
| macOS | Exact match, 613,384 bytes | 19 of 19 passed |
| Debian 13.5 Linux under WSL2 | Exact match, 613,384 bytes | 19 of 19 passed |

The two manifests matched across hosts, including both SeaBIOS ROMs, the Pi boot files, configuration and license notices. The SHA-256 of each `SHA256SUMS` file was `d3669c9d8f5c3387cd8f908ff3d341e574f8d296147c4c06d6589bdd5f5d1309`.

Before merging, we repeated the build on both hosts from the unified Project_Brassyn root with `bash implementations/Brassyn_III/scripts/build-p10.sh`. Both runs verified all 19 files and reproduced the standalone manifest and kernel digests above.

The first standalone Linux build produced a kernel 16 bytes larger because Newlib archived its object files in a different order. The [build script](../scripts/build-p10.sh) now puts the linked members of `libm.a` and `libc.a` in the P10 reference order. The preview kernel checksum remains unchanged.

### Post-merge verification

On January 1, 2027, after [PR #10](https://github.com/James-HoneyBadger/Project_Brassyn/pull/10) merged, we freshly cloned Project_Brassyn on each host. Both clones checked out [537f417](https://github.com/James-HoneyBadger/Project_Brassyn/commit/537f4178b39d9c6c5d79c19025068a7b039965f1). We ran the following command from each repository root with both cross-compilers at GCC 16.1.0.

```sh
bash implementations/Brassyn_III/scripts/build-p10.sh
```

| Host | Preview kernel | Standalone manifest | Git working tree after build |
|---|---|---|---|
| Grey-Jedi (macOS) | Exact match, 613,384 bytes | 19 of 19 passed | Clean |
| DarkSide (Debian 13.5 under WSL2) | Exact match, 613,384 bytes | 19 of 19 passed | Clean |

A byte-for-byte comparison of each output directory with its verified standalone build found no differences. Both builds reproduced the kernel and manifest digests above.

Only the kernel was compared directly with the developer preview. These checks did not include a new physical boot test.

## Physical P10 USB hub test

**PASS on January 1, 2027.** A Raspberry Pi Zero 2 W booted the rebuilt P10 firmware from a spare FAT32 card with a keyboard and mouse connected through the same USB hub. The card used the post-merge build from [537f417](https://github.com/James-HoneyBadger/Project_Brassyn/commit/537f4178b39d9c6c5d79c19025068a7b039965f1) and the [HID diagnostic](../guest/p10-hid-probe.asm). The diagnostic disk matched the preview’s `DOSDISK.IMG` byte for byte.

After `P10 HID PROBE READY` appeared, the tester pressed **A**, moved the mouse, then pressed and released the left button. The display showed SeaBIOS `28aa4634-Brassyn-P10` and the following result.

```text
P10 HUB KBD MOUSE MOVE CLICK RELEASE PASS
```

<a href="images/p10-hid-pass.webp"><img src="images/p10-hid-pass.webp" width="480" alt="Pi Zero 2 W display showing the P10 keyboard and mouse probe PASS message"></a>

This run tested the diagnostic guest. Windows 2000 command-prompt interaction was demonstrated separately below; a dedicated combined keyboard/mouse test under Windows remains a separate item.

## Physical Windows 2000 command prompt test

**PASS — January 1, 2027.** The owner photographed Windows 2000 running on a physical Raspberry Pi Zero 2 W with its desktop visible, a working Command Prompt window and a USB hub/mouse in the test setup. The console reports Microsoft Windows 2000 version 5.00.2195. At `C:\>`, `dir` successfully enumerated the root of the guest system volume, including Windows directories, then returned to the command prompt.

<a href="images/windows-2000-dir-on-pi-zero-2-w.webp"><img src="images/windows-2000-dir-on-pi-zero-2-w.webp" width="480" alt="Physical Pi Zero 2 W running a Windows 2000 command prompt with a successful C drive directory listing"></a>

The owner confirmed that no USB thumb drive was attached during this run. This is evidence of a working Windows command interpreter and guest virtual-disk reads, not evidence of external USB mass storage, guest writes or data persistence. The photograph does not independently identify the firmware checksum; the P10 diagnostic and build-integrity tests above provide the separate verified firmware evidence.

The original photograph was supplied by the owner on January 1; the archived WebP is unchanged (SHA-256 `8c9096b75dda95aacfeb45283dfee1b834de68f8a90c7550e88bab0fd68074eb`). It is documentary evidence, not a distribution of the Windows guest or its applications. All existing release archives and original guest images remain unchanged.

## Physical Raspberry Pi Zero 2 W results

| Test | Result |
|---|---|
| SeaBIOS / x86 bootloader | Observed |
| Windows 2000 NT graphical startup | Observed |
| Logon dialog and user profile loading | Observed |
| Interactive Explorer desktop, Start menu and cascading menus | Observed |
| Physical USB mouse movement and clicks | Observed |
| Explorer Games folder window | Observed |
| FreeCell launch, 52-card deal and four successful moves | Observed; gameplay photograph below |
| Windows 2000 Command Prompt and guest C: directory listing | [PASS](#physical-windows-2000-command-prompt-test) |
| Hardware discovery | Observed; completion not confirmed |
| Keyboard and mouse through one USB hub, P10 diagnostic | [PASS](#physical-p10-usb-hub-test) |
| Combined keyboard/mouse diagnostic under Windows 2000 | Pending dedicated test; interactive CMD and mouse demonstrations observed |
| Physical external USB thumb drive access under Windows 2000 | Pending; no thumb drive in this run |
| Graceful shutdown, repeat cold boot and guest write persistence | Pending |
| Audio, networking, exhaustive stability and performance | Pending |

The photographs and video from the physical session establish visible progress and interaction. Initialization and rendering were unusually slow; no stopwatch benchmark or claim of general stability was made. An Invalid System Time warning appeared before the user profile loaded; RTC handling needs follow-up.

![FreeCell Game 1942 after four successful moves with four occupied free cells](images/freecell-four-moves-on-pi-zero-2-w.jpeg)

*Original owner photograph after four moves, on a different physical Pi Zero 2 W with a black heatsink. The CMD run used the bare Pi Zero 2 W. The game is already underway, not merely launched.*

The full-resolution four-move photograph is retained byte-for-byte (SHA-256 `23e1b7481640758ae1a3d3650f15bd19661f7a884bb19a14f2c3062dea70424c`). The earlier smaller copy remains in the repository as historical evidence.

In prior ARM64 hardware proxy testing, P10 also passed a synthetic USB hub/keyboard/mouse movement, click and release probe; RTC status, double-fault, sparse high-LBA and FreeDOS regressions passed. These are proxy tests, distinct from the physical Windows session.
