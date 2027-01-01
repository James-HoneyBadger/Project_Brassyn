# Apple TV 1 Windows 2000 replay — ACPI timer isolation

> Historical laboratory record. Earlier pending or failed results refer to their recorded test dates, not the current release. See [current validation and physical status](validation.md) and the [public source preview](../README.md). Original hardware and private engineering material remain protected.

> Historical research record. The current project is Honey Badger Computer, a two-OS system. See [current status](validation.md) and [installation policy](installer.md); this record is not deployment guidance.

2026-12-27. Private owner-local QEMU diagnostic only; not a physical boot or installer qualification.

## Findings

- The initial captured-ACPI replay reached the Windows kernel entry marker and triple-faulted. A separate later debugger trial reported `Bad RSDT pointer`. A local, explicitly opt-in Windows 2000 loader experiment selected the 32-bit RSDT and handled the absent application-compatibility database pointer. This later local build did not triple-fault within the replay deadline, but it did not reach the desktop.
- The new follow-up repeated the later build using the same private installed test disk in QEMU snapshot mode. The exception trace showed a divide exception (vector 0), then a null-address page fault. An independent hardware breakpoint verified that the instruction was `div %ecx` with ECX zero. This is established for the replay, not for the real Apple TV.
- Inspection of the owner-captured FADT identified PM timer port 0x408 in both legacy and extended fields. A separate diskless QEMU PIIX4 memory-tree inspection showed that its emulated ACPI timer is mapped at 0x608–0x60b, not 0x408.
- A controlled third run changed only the two timer addresses and the FADT checksum in an isolated copy of the private capture. Through the same bounded replay (27 three-second samples), the divide exception disappeared (one in the unmodified capture, zero in the timer-aligned copy). No triple fault occurred in either later run. The aligned run progressed into additional initialization before a distinct page fault at virtual address 0x00000001. It did not reach the desktop. This is evidence for a replay timer mismatch; it does not establish the origin of the physical reboot.
- A separate prior synthetic-firmware run of the experimental framebuffer miniport recorded adapter initialization, successful mode queries, set-mode and framebuffer mapping. It reached a varied 720p framebuffer, but the original Apple TV capture is still unqualified and the physical HDMI display has not been tested with that driver.

## Reproduction

With the owner's private captured FADT in a regular file, use:

```
python3 tools/qemu_fadt_timer.py private-capture/FACP private-replay/FACP
python3 -m unittest discover -s test -p test_qemu_fadt_timer.py
```

Use the derived FADT only in the existing private PIIX4 QEMU replay. Verify the emulated timer mapping independently before use. The helper refuses invalid signatures, lengths, checksums, timer fields and existing destination paths. It does not modify the source file. The two synthetic unit tests passed on Acer, and the helper reproduced the exact derived FADT used in the isolated replay.

The privately staged QCOW2 images and loader hashes matched before and after the follow-up; `qemu-img check` passed. The original captured FADT hash also remained unchanged. No physical drive was mounted, altered or used by these replay tests. No private firmware tables, Windows binaries, patched loader binaries, disk images or screenshots are included in this commit.

## Next gate

Inspect the new page fault and reconcile the shared ACPI/PIC/PCI assumptions between the ICH7 Apple hardware and the PIIX4 emulator; do not copy an emulator-specific timer address to physical firmware. A subsequent physical test must use a separately prepared disposable drive or read-only diagnostic media, with the stock drive disconnected for any Windows boot that can write storage. Confirm the actual machine's timer and display parameters before considering a hardware boot candidate. The physical reboot, Windows desktop and internal multiboot installation remain unqualified.
