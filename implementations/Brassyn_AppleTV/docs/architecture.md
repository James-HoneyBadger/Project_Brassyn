# Architecture

Honey Badger Computer targets AppleTV1,1 (A1218), a first-generation Intel Apple TV. Its product scope is exactly Windows 2000 Brassyn and Mellivora/OS.

## Boot model

```text
Apple TV firmware
  -> compatible owner-supplied Apple loader
  -> HB_Boot IA-32 Mach-O
  -> validated framebuffer, input and boot selection
       -> Mellivora/OS
       -> Windows 2000 Brassyn (NTATV / FreeLoader)
```

This is the intended integrated architecture, not a claim that both OSes currently boot from the physical internal menu. The existing private Windows path is working and remains unchanged; research images are independently built.

## Menu and input

The menu has two rows and preserves the existing catalog target IDs: Mellivora = 1, Brassyn = 4 (zero-based internal slots 0 and 3). IDs 2 and 3 are reserved legacy catalog identifiers; they cannot be selected or staged. Up/Down wraps between the two OSes, Enter/Select opens details, and Escape/Menu opens diagnostics or returns. A mouse can select a row and open details. An explicit confirmation guards supported resident or emulator handoff.

The preboot input stack and Windows USB stack are independent. Preboot research includes UHCI, guarded EHCI, HID and IR parsing, and incremental framebuffer repaint. Physical IR and general controller compatibility remain unqualified. The working Windows companion-routing configuration uses both HID devices through one shared hub; FreeLoader's Apple TV keyboard-console limitations remain separate.

## Storage and transfer

The source has bounded read-only catalog and ATA probes, guarded payload validation and isolated emulator handoff builds. Mellivora uses a matching kernel and live archive; the Windows path verifies and maps an NTATV PE loader. Catalog digests detect corruption and are not signatures. A persistent HBFS partition on synthetic media is research, not a qualified physical write path.

The original internal drive, bootloader, Windows installation, and independent rescue USB are preserved. Recovery is not a third menu entry. See [handoff](handoff.md), [installation policy](installer.md), and [validation](validation.md).
