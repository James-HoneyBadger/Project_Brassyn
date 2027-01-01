# Validation

Last updated: January 1, 2027. The December 28 hardware and private VM records are retained below.

| Check | Status |
| --- | --- |
| December 28 Acer `make check` | Passed on the two-choice candidate and new installation-kit tools (19 Python tests at that checkpoint) |
| January 1 public preview `make check` | Passed on x86-64 Linux (31 Python tests plus native checks) |
| January 1 public preview emulator tests | Both `make emulator-test` and `make internal-menu-emulator-test` passed, including valid/corrupt payload cases and unchanged read-only fixtures |
| Downloadable source preview | Published, downloaded back and SHA-256 verified; see [export notes](../EXPORT-NOTES.md) |
| Acer `make emulator-test` | Passed: framebuffer, USB/keyboard/mouse menu, EHCI and guarded handoff fixtures; read-only media unchanged |
| Acer `make internal-menu-emulator-test` | Passed: both internal-disk handoff fixtures and corrupt-digest rejection; read-only fixture unchanged |
| Windows desktop on actual Apple TV | Owner-confirmed native 1280×720 desktop and practical keyboard and mouse operation |
| Same-hub Windows replay | 138/138 interleaved keyboard reports and 138/138 mouse reports; expected Notepad text and normal guest poweroff |
| Pointer acceleration disabled | Emulator-qualified linear response; no physical preference change applied |
| Physical FreeLoader navigation | Not qualified; independent of Windows USB input |
| Physical dual-boot integration | Pending |
| Physical mouse smoothness and shutdown | Further owner verification needed |

The standard emulator handoff tests use synthetic loader and kernel fixtures. The private Windows replay is a separate qualification activity using owner-local copies. Simulation timing does not establish real USB latency or hardware smoothness.

## Private combined-disk qualification — December 28, 2026

Acer QEMU, using a disposable child overlay of the designated 160 GB virtual
spare: Mellivora cold boot and persisted-file read, actual Brassyn loader
entry and FreeLoader C startup, Windows 2000 graphical logon and desktop,
Notepad typing, shared-hub pointer movement and normal guest poweroff,
then two independent Mellivora cold boots and reads of the same file.

The successful configuration used one full-speed QEMU USB hub, a USB
keyboard and USB mouse on its two child ports, and PS/2 disabled. The
earlier shared-hub login attempt timed out; the successful replay also
waited for the logon screen and used Tab/Enter. These changes were tested
together, so the cause of the earlier failure is not isolated. Separate
screenshots show pointer motion in both directions, typed Notepad text,
and the Shut down selection. This is not a physical input or latency test.

Strict HBFS consistency and SHA-256 equality of the full HBFS partition
passed after the Windows session and subsequent cold boots. QCOW2 integrity,
backing-chain metadata checks and the designated spare's own integrity
passed. Disposable overlays and redundant extraction files were removed.
No physical storage device was opened for writing.

The existing private separate-drive raw candidate also passed its
independent seven-partition GPT/extent preflight again on the Mac. Its
status remains `OFFLINE_EXTENTS_VERIFIED_NOT_INSTALL_READY`; physical EFI
boot, runtime handoffs and restoration remain unverified. No matching,
independently identified expendable physical destination was connected
to the Mac or Acer. Do not flash the QEMU fixture or the offline candidate.
The original Apple TV disk, its backup and golden releases remain protected.

## Acceptance criteria

- Only two OS choices, with both keyboard and pointer navigation and separate diagnostics.
- Correct, bounded verification and transfer for each target; absent, malformed or corrupt components fail closed.
- Working Windows baseline and bootloader remain intact; no reinstall or repartitioning.
- Both physical input devices usable concurrently through the same hub; normal shutdown and restart reproducible.
- Reading or writing a synthetic disk cannot touch the physical device or its backups.
- No proprietary OS media, hives, captures, credentials or private disk data uploaded.

See [current USB evidence](apple-tv-1-usb-companion-investigation.md) and [historical evidence](history.md).
