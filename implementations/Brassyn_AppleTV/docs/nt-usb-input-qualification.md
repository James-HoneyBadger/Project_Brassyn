# Windows 2000 USB input qualification — Apple TV 1

> Historical laboratory record. Earlier pending or failed results refer to their recorded test dates, not the current release. See [current validation and physical status](validation.md) and the [public source preview](../README.md). Original hardware and private engineering material remain protected.

2026-12-28. Research branch only; the working internal loader is frozen.

**Latest status:** the actual Apple TV is now usable with keyboard and mouse together through the same USB hub after the guarded Windows-only companion-routing trial. The owner reports minor mouse roughness. The sections below preserve the chronological investigation, including rejected results. See [the companion-routing record](apple-tv-1-usb-companion-investigation.md) for current evidence and emulator limits. FreeLoader navigation on the physical unit is still a separate outstanding gate. No reinstall or bootloader replacement.
No Windows binaries, images, credentials or private drive contents belong
in this repository.

## Native observation

The actual Apple TV booted from the existing internal PATA drive through
HB Anarchy and FreeLoader to Windows 2000 Professional SP4 graphical
Administrator logon. The physical keyboard did not respond and no mouse
pointer was visible. Do not reinstall or replace the disk.

## Emulator controls

Acer replay used the existing private EFI-style emulator loader
(SHA-256 c3e55daa6c2b1b2cf76ad95ee7e0b6321fdfe84d442da6da19daa6bf4bd2b8cc)
and disposable QEMU snapshots, with the following input-device arguments:

```
-machine pc,accel=tcg,i8042=off
-usb -device usb-kbd,port=1 -device usb-ehci -device usb-mouse
```

QEMU reported the keyboard on a 12 Mb/s USB bus, the mouse on a 480 Mb/s
USB bus, and the active QEMU HID Mouse. No emulated i8042 controller.
Framebuffer captures confirmed logon focus changes after Tab and
successful login after Enter. A repeat captured the Windows desktop
before and after HMP `mouse_move 150 100`: 620 pixels changed in the
bounding rectangle (640,359)–(956,583); the cursor visibly relocated.
The baseline therefore passes USB keyboard login and mouse motion,
and a further repeat passed the mouse click test: moving to the Getting
Started dialog's Exit button and issuing mouse button down/up dismissed
the dialog, leaving the Windows desktop. These are emulator passes only.

## Candidate isolation

The offline laboratory NTFS image lacked standalone mouhid.sys,
usbehci.sys, usbhub20.sys and usbport.sys. That does not establish that
the files are absent after actual hardware Plug and Play enumeration.
A private SP4-source candidate added these four files and INF-derived
service registrations plus PnP critical-device bindings. Its NTFS
consistency check and file readback hashes passed, but the emulator
stalled at Windows boot video (DISPLAY RESET), no input response, no
observed Windows disk writes, in the 114-second run. **Reject this
expanded profile for physical deployment.** A no-EHCI topology also
failed to reach kernel handoff and is not a valid Windows input test.

The separate `--uhci-only` research profile adds the mouse service,
mouse HID binding and ICH7-specific UHCI mappings without broad
USB/EHCI class bindings. On the proven mixed UHCI/EHCI QEMU topology, the narrower profile also
stalled at DISPLAY RESET with zero observed Windows writes and identical
framebuffer hashes before/after keyboard and mouse input. **Reject this
profile for physical deployment as well.** The same-controller UHCI-only
topology did not even reach the handoff marker.
The helper operates on an independently extracted SYSTEM hive, creates
a new output, and preserves the other control sets. It is not an
installer or disk-writing program.

## Hardware-specific lead

The owner-captured PCI inventory identifies controller functions 00:1d.0
(8086:27c8, ICH7 UHCI) and 00:1d.7 (8086:27cc, ICH7 EHCI).
The passing emulator instead enumerates 8086:7020 and 8086:24cd.
The physical boot used the ACPI PIC HAL. The captured DSDT implements
_PIC and PIC-mode PCI interrupt links for device 1d, as well as APIC-mode
GSI routes. USB interrupt delivery and controller ownership are suspects,
not established causes; check current hardware enumeration and logs.

## Physical readback after first native boot

Read-only rescue acquisition on December 27 confirms that the working
OSBoot partition still has MD5 2c7387c87b28703d135e2b5c7e766d31. The actual
Windows NTFS partition was unmounted. Its current MFT, SYSTEM hive and
SetupAPI log were captured with independent source checksums. The hive
sequence numbers agree (140/140). All four previously absent laboratory
files are now present in the physical Windows installation at the expected
SP4 hashes. Windows automatically installed the actual ICH7 UHCI/EHCI
controllers, the external USB 2.0 hub, HID interfaces and keyboard/mouse
services. The captured Enum entries show ConfigFlags=0 for both ICH7
controllers and the attached input devices. SetupAPI records a device
requiring a reboot (query-remove veto). Both keyboard and mouse are
behind the EHCI hub in Penbuntu; UHCI has the internal IR receiver.

This supersedes the hypothesis that the physical installation lacks the
four drivers. Do not replace the Windows USB stack. The next test is a
second native cold boot with the same ACPI PIC selection and hub/input
configuration, rescue stick removed. No disk writes or reinstall are
needed for this test. Actual input usability is still pending.

## Physical gate

Return to the existing external Penbuntu rescue environment; verify
the physical disk identity and absence of mounts/swaps before any
read. Capture current USB PCI topology, controller ownership state,
and the current Windows hive, SetupAPI logs and relevant driver files
from a read-only snapshot. Do not apply a stale NTFS delta from before
the successful native start. Compare actual hardware enumeration with
the USB-only emulator control, isolate the minimum correction, validate
on a disposable copy, back up and verify every changed block, and write
only the Windows NTFS partition. Preserve the OSBoot partition and
working loader checksum; verify rollback and native desktop input.

No physical write from this qualification session has been made.

## Second native boot: input still fails

The owner reported that the second boot still has no working USB keyboard
and no visible mouse pointer. The Windows installation and working loader
are unchanged. The first-boot registry confirms the expected physical
UHCI/EHCI controller and HID driver bindings and standard keyboard/mouse
class upper filters; do not assume missing drivers or replace the USB
stack. Rescue-mode System event log and current registry capture are
required to identify the runtime failure. The previous mixed-controller
emulator keyboard, pointer and click qualification remains valid. A
both-EHCI preboot test did not reach NT handoff, so cannot establish
Windows EHCI behavior. A separate EHCI hotplug replay passed: Windows reached graphical logon
with the normal preboot UHCI keyboard; the test attached a second
480 Mb/s USB keyboard on the EHCI bus, removed the UHCI keyboard, and
confirmed only the EHCI keyboard and mouse remained. Tab changed focus,
Enter logged in, and the EHCI mouse moved and clicked Exit to dismiss
Getting Started. PS/2 remained disabled throughout. This demonstrates
that the emulator's Windows EHCI controller supports both devices, not
that the physical ICH7 high-speed hub and interrupt path is qualified.
A private single-DWORD i8042 (absent legacy PS/2 controller) isolation
experiment is in progress. No physical change is authorized by these experiments
alone; retain the working loader and original Windows installation.

## Native desktop and one-DWORD input isolation

The owner photographed the native Windows 2000 desktop on the physical
Apple TV and reported that keyboard input eventually worked, but was
laggy and sometimes repeated; the mouse remained unusable. A hardware
wizard exhibited incomplete painting. The desktop is a verified boot
milestone, not a qualified usable workstation.

A fresh independent-checksum read-only rescue capture confirmed all
USB driver files and the physical controller/HID bindings. The latest
SetupAPI failures concern unrelated Apple ACPI, GPU and wireless devices
(no compatible driver), not missing USB HID binaries. The System event
log contains earlier keyboard HID warnings but no conclusive current
USB controller failure. No general USB stack replacement is justified.

The private emulator trial disabled only `i8042prt` (the legacy PS/2
port driver, for hardware absent from the Apple TV), changing its
`ControlSet001` Start DWORD from 1 to 4. With no emulated PS/2 controller,
Windows reached logon, accepted USB keyboard input, reached the desktop
and accepted mouse movement/clicks. This is a regression-safety test,
not proof that the physical input symptom is caused by i8042prt.

On the actual test unit, the current SYSTEM hive had matching sequence
numbers and the NTFS volume reported clean. The owner-authorized trial
changed one byte in a single 4 KiB Windows NTFS page with the exact
preimage saved privately and independently verified. Post-write readback
matched the candidate; the complete OSBoot checksum remained unchanged.
No other partition, bootloader, Windows binary or control set was
changed. The next cold-boot test uses the existing ACPI PIC entry.
Physical keyboard repeat/latency and mouse usability remain pending.

## Physical PS/2 isolation regression and FreeLoader menu

The owner reports the one-DWORD isolation trial is worse: neither keyboard
nor mouse now works in Windows. Reject this trial on physical hardware;
the emulator pass is not sufficient. Restore only the current
`ControlSet001\\Services\\i8042prt\\Start` DWORD from 4 to its original
value 1 after booting rescue Linux, verifying the current hive and
partition identities. Do not restore a stale whole-page image over a
potentially updated hive. Do not change OSBoot, the installed loader, the
partition map, or other registry values. Physical rollback completed and verified on the original internal disk
on December 27. With the NTFS volume unmounted and clean, the current
SYSTEM hive sequence numbers agreed (160/160). The single DWORD was
restored from 4 to 1; readback matched the original page. OSBoot MD5
remained 2c7387c87b28703d135e2b5c7e766d31 and the FAT partition MD5
remained 87fc5434570ac3a24c0d123333cdb541. No bootloader was changed.
After rollback, the owner reports intermittent keyboard response again,
with no mouse pointer. Physical Windows input remains unqualified.

The separate FreeLoader issue was independently reproduced using the
private production Apple TV emulator with PS/2 disabled and USB keyboard
attached. HB Anarchy accepted selection and reached FreeLoader 3.2.
Four alternating Down/Up presses were injected before expiration of the
30-second countdown. All twelve captured selection-row regions were
identical, although the FreeLoader clock and timeout changed. The new
`test/ntatv_menu_navigation.py` comparison correctly rejected the baseline.
This is a failing navigation test, not a fixed build.

The NTATV binary identifies upstream ReactOS-derived commit
`99783dfceb59ada8704cc2bbbd625d171447a32c`. The corresponding
[Apple TV console source](https://github.com/DistroHopper39B/reactos/blob/99783dfceb59ada8704cc2bbbd625d171447a32c/boot/freeldr/freeldr/arch/i386/appletv/appletvcons.c)
confirms that the keyboard availability and character-read functions are
unimplemented: the former always reports no key and the latter never
returns. Neither Windows USB registry changes nor changing the PS/2 model
can resolve that missing pre-kernel implementation.

A separate source checkout of the exact upstream commit is available for
development. The experimental upstream USB branch
`4efc19d97c38f304baeb75daf1c342aee862b82d` is a reference only: its
DMA allocation glue does not enforce requested alignment, and its HID
queue handling requires review. Do not replace the validated NTATV
binary with that branch wholesale. Implement and qualify an isolated
FreeLoader USB console backend, including correct extended-key sequences,
bounded input polling, proper DMA ownership and shutdown before the NT
handoff. Require USB-only Up/Down, Enter, timeout/default and F8
navigation, followed by the existing Windows graphical boot and USB HID
regression checks, before authorizing a physical candidate. No new loader
has been deployed. No Windows binaries, private disk images, or raw
framebuffer captures are included in the public repository.

## Post-rollback USB topology and navigation replay

Rescue enumeration confirms both low-speed physical HID devices behind a
480 Mb/s multi-transaction-translator hub (1a86:8091). ICH7 EHCI and UHCI
share APIC IRQ 20 in rescue Linux. The QEMU direct USB replay reproduced
the FreeLoader selection failure. A separate full-speed emulated UHCI hub
trial halted in HB Anarchy before FreeLoader or NT handoff; this is not
a Windows input result and does not reproduce the physical high-speed
multi-TT topology. The owner has explicitly rejected single-device or hub-bypass testing.
Both physical HID devices must remain attached through the same hub for
all further qualification.
FreeLoader currently has no mouse menu interface; keyboard navigation
must be implemented independently. No claim of repaired input is made.

A separate disposable emulator replay connected the virtual full-speed
hub and both HID devices after reaching the Windows logon, removing the
original direct devices. The captured logon focus changed after Tab,
Enter reached the desktop, and mouse movement/click dismissed Getting
Started. The final capture shows the pointer. This is a Windows-only
hotplug pass, not a cold-boot hub or actual ICH7/low-speed split-
transaction qualification; the physical result remains failed.

## Reproducible private replay

The branch includes the synthetic Apple TV memory/framebuffer option in
`test/qemu_support.py` and the opt-in `test/ntatv_private_probe.py` runner.
Supply an independently prepared private loader and private regular-file
raw/qcow2 image; never point it at a physical drive. The runner disables
PS/2 and networking, uses QEMU snapshot mode and writes local private
captures, with explicit FreeLoader row recognition and a nonzero exit
when navigation fails. Review Windows keyboard and mouse captures
separately. The public host checks pass; the improved menu validator
correctly rejects the captured original FreeLoader baseline. No Windows
images or boot binaries are provided.

```sh
python3 test/ntatv_private_probe.py /private/loader.macho /private/disk.qcow2
```

The exact published replay was also run on Acer against the known working
private image: USB-only FreeLoader Down failed as expected, the countdown
continued to the ABCD handoff, and the VM remained running during the
Windows observation interval. The replay returned 1, correctly preserving
the failed navigation gate. The exact upstream FreeLoader source revision
above was independently compiled to Mach-O on Acer; this unmodified
baseline build still contains the keyboard stubs and is not a repair or
an approved physical replacement. The existing hardware loader remains
frozen.


## Shared-hub cold-boot qualification (December 27)

The repository is private pending usable physical hardware. Both HID
devices must be on the same external hub at power-on and throughout all
tests. No direct connection or single-device qualification is acceptable.

The emulator cold-boot fixture now has a USB 1.1 full-speed hub on UHCI,
keyboard on port 1.1, mouse on port 1.2, and the separate idle EHCI
controller required by the existing loader. The old no-EHCI hub trial
halted before FreeLoader, so was not a valid Windows test. With both
controllers present, the original pinned loader reached Windows on the
shared hub, Tab changed logon focus, Enter reached the desktop, and
mouse movement/click dismissed Getting Started. FreeLoader navigation
still failed with the original loader, as predicted.

A separate, emulator-only FreeLoader console module was built from the
existing HB UHCI/EHCI polling code and bounded, fixed-address ABI glue.
It replaces only the three verified MachVtbl pointers in the private
emulator staging copy, not the original internal bootloader. Source,
isolated build script and exact integration contract are in
`test/freeldr_console/`. Its module SHA-256
`8f1b954164023200fdd106a1c3847a409b0de090390c1d2222d2f53e88f65bc0`
was reproduced byte-for-byte using the branch source. The original
working private loader SHA-256 remains
`c3e55daa6c2b1b2cf76ad95ee7e0b6321fdfe84d442da6da19daa6bf4bd2b8cc`.

Actual private emulator results, with both devices attached through
the same hub from cold boot and no PS/2 controller:

- Four FreeLoader Down/Up cycles passed; three cycles interleaved
  with mouse movement and button clicks.
- F8 opened the advanced options, Escape restored the selected PIC
  entry, and Enter booted the existing Windows installation.
- Independent no-key countdown test also booted the default PIC entry.
- Both runs emitted KQABCD, marking module startup, verified USB
  quiescence before NT, and the existing NT handoff.
- Windows logon focus, login, visible moving mouse pointer and mouse
  click dismissing the Getting Started dialog passed in the explicit
  navigation run. In the default-timeout run, Notepad was opened by
  keyboard and displayed exactly two typed lines, `hubtest` and
  `abc123`, with mouse movement interleaved. No missing or repeated
  characters were observed in that short sequence.
- QMP confirmed the keyboard and mouse remained on ports 1.1/1.2 of
  the same hub before and after NT boot. All Windows writes were to
  disposable QEMU snapshots. No physical drive or loader was modified.

The short Windows test does not constitute prolonged typing endurance.
Stock QEMU's full-speed hub does not emulate the physical 480 Mb/s
multi-TT hub and two low-speed devices, nor the exact ICH7 interrupt
routing. Hardware input remains failed/unqualified. The candidate is
emulator-only; initialization failure paths and physical DMA routing
have not been qualified. Keep the physical unit in rescue Linux and
the working loader frozen until a safe physical candidate is ready.

Replays (private media only; frames require visual review):
```sh
python3 test/ntatv_private_probe.py /private/candidate.macho /private/disk.qcow2 --mode navigation --expect-console --typing
python3 test/ntatv_private_probe.py /private/candidate.macho /private/disk.qcow2 --mode timeout --expect-console --typing
```
