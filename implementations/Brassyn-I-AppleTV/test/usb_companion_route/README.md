# Standalone companion-routing research driver

**Emulator research only. Not a physical Apple TV driver release.** This directory is deliberately outside production targets. The boot-video approach hung during early Windows boot; do not deploy it. The standalone boot-start helper attempts the routing change later, without changing the bootloader or display driver. Its status is diagnostic, not an assertion that input functions.

Build the diagnostic emulator variant with the i686 MinGW compiler:

```sh
i686-w64-mingw32-gcc -DHB_COMPANION_EMULATOR -Os -flto -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -nostdlib -shared -s -Wl,--subsystem,native:5.0,--entry,_DriverEntry@8,--image-base,0x10000,--no-insert-timestamp -o hbusb.sys driver.c companion.c -lntoskrnl -lhal -lgcc
```

The helper requires exactly one recognized EHCI controller, the memory resource enabled, bus mastering disabled, schedules stopped, interrupt enable clear, and a valid MMIO capability header. It attempts to clear CONFIGFLAG only after these checks. Emulator trace characters: J = DriverEntry, R = released, A = already clear, F = guard refused. No trace character proves that Windows input works.

`prepare.py` is a disposable image preparation experiment using Python hivex. It creates a new hive rather than editing its input. Do not run against a physical drive. Only an independently verified, reversible Windows-side implementation may be considered for hardware. The physical hub's low-speed split transactions are not modeled by the QEMU full-speed hub.

No Windows files, driver binaries, hives, or images are provided. See [the companion investigation](../../docs/apple-tv-1-usb-companion-investigation.md).
