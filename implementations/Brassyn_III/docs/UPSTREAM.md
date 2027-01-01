# Upstream credits and source revisions

Brassyn III integrates existing open-source components, not a new x86 CPU implementation from scratch.

| Component | Source | Pinned revision |
|---|---|---|
| Circle | https://github.com/rsta2/circle | `20bc3101116de089a9a6deb6d5d909725cbf26be` |
| Tiny386 | https://github.com/hchunhui/tiny386 | `10003c36b948662e5851cff5ca448aaeea78c207` |
| SeaBIOS | https://github.com/coreboot/seabios | `28aa46349b97ef0ebf742ae4fb9f9fad03578670` |
| Newlib | https://github.com/mirror/newlib-cygwin | `26f7004bf73c421c3fd5e5a6ccf470d05337b435` |
| Raspberry Pi boot firmware | https://github.com/raspberrypi/firmware | `0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68` |

Circle also contains the FatFs integration. Tiny386 supplies the SeaBIOS patch and configuration; our build scripts apply them and make the BIOS and VGA BIOS from source. The integration patches in `scripts/patch-p4.py`, `scripts/patch-nt.py`, and `scripts/patch-p9.py` apply to the pinned Tiny386 source.

Project-owned integration source: GPL-3.0-or-later (see LICENSE). Circle is GPL-3.0-or-later; Tiny386 is BSD-licensed; SeaBIOS and Newlib include their own license terms; FatFs and Raspberry Pi firmware retain their notices. For exact upstream terms consult the pinned upstream repositories; additional notices from the qualification payload are retained in [LICENSES](../LICENSES/). The Git tree contains no upstream binary payloads. The separate [preview](https://github.com/James-HoneyBadger/Brassyn_AppleTVII/releases/tag/v0.1.0-preview) includes the unmodified licensed Raspberry Pi boot binaries and source-built SeaBIOS ROMs, with notices and a corresponding-source archive; its DTB helper retrieves the exact pinned official file.

The emulator work and integration were AI-assisted. Thanks to all the upstream maintainers and contributors who made this experiment possible.
