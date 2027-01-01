# Honey Badger Computer Apple TV emulator

The repository includes the synthetic Apple TV boot environment, QEMU host integration, generated payload fixtures, and automated regression tests. QEMU is installed separately; there is no proprietary Apple firmware or Windows disk in this directory.

## Start the emulator

On an x86 Linux host with Python 3, GNU Make, GCC/G++ with IA-32 support, binutils and qemu-system-i386:

```sh
python3 emulator/launch.py
```

This builds the native menu, starts diskless QEMU with a synthetic EFI map, and connects a USB keyboard and mouse through one virtual hub. The launcher writes the guest framebuffer to `build/emulator-menu.png` after each command. Open that image in an image viewer and refresh after each action.

Commands: `up`, `down`, `enter`, `escape`, `move X Y` (signed relative counts), `click`, `frame`, `quit`. Use `--snapshot` to capture the initial menu and exit or `--frame PATH` to choose a PNG output. It is intentionally diskless: OS entries are visible but no OS payload is installed.

## Automated qualification

```sh
make check
make emulator-test
make internal-menu-emulator-test
```

- `test/qemu_support.py`, `test/smoke.S`, `test/smoke.ld`: synthetic firmware shim, boot arguments, framebuffer and QMP.
- `test/qemu_menu.py`, `test/qemu_ehci.py`: menu and USB controller tests.
- `test/qemu_handoff.py`, `test/qemu_internal_menu.py`: guarded synthetic handoff, malformed payload rejection and read-only image preservation.
- `test/ntatv_private_probe.py`: opt-in private Windows replay using owner-supplied compatible loader and a disposable disk image. Run `python3 test/ntatv_private_probe.py --help` for its options. The private Windows image, firmware captures and test outputs must never be committed.

The launcher and three Make targets were exercised on Acer on December 28, 2026. On January 1, 2027 the public source export passed all three Make targets again on x86-64 Linux. The emulator does not duplicate the exact physical USB timing or Apple firmware. See [validation](../docs/validation.md).
