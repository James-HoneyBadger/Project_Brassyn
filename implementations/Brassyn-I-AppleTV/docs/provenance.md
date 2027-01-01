# Source provenance

The original HB_Boot menu and menu tests are independent of Vega/OS itself.
The platform layer (Mach-O packaging, IA-32 entry/linker, boot argument
validation, framebuffer glyphs/console, UHCI driver, hub and HID/IR decoder,
plus associated fixtures and synthetic firmware helpers) is adapted from
James Temple's GPL-3.0-only [Vega/OS Apple TV experiment](https://github.com/James-HoneyBadger/Vega_OS/tree/6123b91607171f7220318d54e653b77d23d22f3b/Experiment/AppleTV1).
The namespace and build targets have been isolated for HB_Boot.

No Apple binaries, stock OS source, proprietary Windows files, NTATV
binaries or unrelated desktop application code are bundled.

The EFI memory planner, Mellivora layout definitions, relocated guarded
trampoline and planner tests in this project are adapted from James
Temple's GPL-3.0-only Mellivora/OS Apple TV experiment
(`Experiment/AppleTV1/boot/handoff`, previously qualified source commit
`72c0946c816237d74848aeaf5f2bbb76f7308390`). C++ static-assert compatibility,
full verification and Vega handoff integration are HB_Boot changes.
