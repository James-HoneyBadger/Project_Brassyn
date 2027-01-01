# Apple TV 1 physical qualification — 2026-12-26

> Historical laboratory record. Earlier pending or failed results refer to their recorded test dates, not the current release. See [current validation and physical status](validation.md) and the [public source preview](../README.md). Original hardware and private engineering material remain protected.

> Historical research record. The current project is Honey Badger Computer, a two-OS system. See [current status](validation.md) and [installation policy](installer.md); this record is not deployment guidance.

Device AppleTV1,1 (Penbuntu Linux 2.6.24.3 rescue, authenticated read-only
Telnet from the owner's Mac). No internal volume was mounted. The Linux
block statistics reported zero writes/zero sectors written to both disks.
This does not prove pre-Linux firmware activity. No block device was opened,
no installations or reboot, no physical medium modified by diagnostics.

- Intel family 6 model 13 stepping 8, 1.000 GHz, SSE2, 2 MiB L2,
  251700 KiB usable of 256 MiB physical.
- ICH7 UHCI PCI 00:1d.0 8086:27c8, I/O 0x2020..0x203f,
  IR receiver 05ac:8241 at root port 2, interrupt IN 0x82, 8 bytes, 1 ms.
- ICH7 EHCI PCI 00:1d.7 8086:27cc, MMIO 0x22305000..0x223053ff,
  IRQ 20 shared with UHCI. External 1a86:8091 high-speed four-port
  hub; 346d:5678 high-speed stick on port 2, 04d9:a088 low-speed
  boot keyboard on port 4, interrupt IN 0x81, 8 bytes, 10 ms.
  Actual hub interface advertises protocol 2. The keyboard requires
  transaction-translator split transactions.
- NVIDIA 10de:01d7, framebuffer observed by Linux at 0x10028000,
  1280x720x32, pitch 5120, aperture 16 MiB. Linux reports VESA channel
  shifts 24:16:8:0; firmware pixel format still requires visual verification.
- RTL8139 Ethernet, Broadcom 14e4:4328 wireless.
- Samsung HM160JC internal PATA: 312581808 sectors, four partitions;
  removable rescue stick 122880000 sectors. The ATA controller is
  8086:27df. Neither disk is a native target in physical menu builds.

## Firmware memory plan

Linux /proc/iomem reports RAM 0x00100000..0x025affff,
reserved 0x025b0000..0x02600fff, then RAM through 0x0f170fff.
The reservation may be loader/Linux-specific, not necessarily an EFI
descriptor. Model it conservatively in tests; never infer authorization
from Linux's map when native boot arguments supply EFI descriptors.
The planner now keeps only the lower 20 MiB kernel/archive window fixed,
selects a page-aligned 32 MiB conventional root, chooses disjoint scratch
above 52 MiB, and projects both allocations/metadata/holes as reserved
in E820. G1 guarded kernels refuse a relocated root; G2 is the matching
new Mellivora contract. Physical transfer remains disabled.

## EHCI candidate

The separate `mach_kernel.ehci` research target is gated to the observed
ICH7 BDF, identity and assigned BAR (no speculative BAR sizing/reassignment).
It validates the entire loader-owned DMA image, refuses BIOS ownership/SMI,
routes low/full-speed root ports to companions before UHCI startup,
and enumerates one high-speed root hub, one tier of low/full-speed boot
keyboards using EHCI split control/interrupt queues. No storage commands,
ATA, executable handoff or installer. Unsupported ports are isolated
without powering them off. DMA buffers are file-backed, descriptor reuse
requires schedule-stop acknowledgement, and failure disables bus mastering.
The first build handles only boot-time topology; hotplug recovery is not
qualified. The QEMU-specific build is not deployable. Host queue tests
and synthetic controller tests do not verify transaction translators
on the real hub.

## Removable first boot

The saved owner-provided recovery image has a 64 MiB HFS+ partition
with Apple Recovery GPT type, a working loader and original boot plist.
Create a disposable copy of the HFS volume; replace only its
`mach_kernel` with the HDMI-only build, retaining the working loader
and metadata. `tools/prepare_image.py` creates a new regular-file GPT
image using the copied volume with valid primary/backup headers.
It does not open physical drives. No Apple loader, original rescue
image or proprietary binaries are included in this repository.

First test HDMI-only, then separately qualify `mach_kernel.ehci` via
the Apple remote and keyboard. Do not write any image to the internal
drive or the working rescue stick. Verify the unique expendable USB
identity and size before any target-media operation. Do not attempt
native OS transfer until physical firmware/memory and input are qualified.

## Qualification evidence

- Local and Acer host checks passed, including the relocated E820 root
  at 0x02601000 for the modeled physical map, DMA ownership validation,
  EHCI QH split masks/endpoint limits, and no physical storage/launch symbols.
- Acer QEMU with separate PIIX UHCI and emulated Intel EHCI: 14 exact
  framebuffer comparisons including keyboard navigation, details and
  diagnostics. A direct high-speed USB storage fixture completed device
  and configuration descriptor reads, was not configured for storage,
  and remained byte-for-byte unchanged. No NIC or physical disk attached.
  QEMU does not reproduce the actual high-speed hub's TT.
- Real G2 Mellivora controlled kernel plus matching 316-entry live archive
  booted from the generated read-only USB in synthetic firmware with the
  modeled physical hole; real allocator, HBFS v4 root, keyboard console,
  `help/mem/ls/cd/pwd/echo`, installer refusal, framebuffer, and unchanged
  fixture all passed. Kernel SHA-256
  779ca2c13a5e903e583a7fbe39bfff7129b75f1574ec987a78fffb827723b1b5;
  archive SHA-256
  4cd95dc613394ee268cf4e48c170962bc747601c8d9388add41c270e694efe6b.
- A 128 MiB local, regular-file recovery image was assembled from a copy of
  the user's known working HFS+ recovery volume with the HDMI-only image
  at `mach_kernel`. GPT validation and exact kernel readback passed.
  HDMI-only candidate SHA-256:
  5bc15b1504f804fecd768cedf321e9504f41374e12949dd97d74d32afff7ec73.
  No physical USB device was modified during preparation.

## Physical boot observations (26 December)

- Photograph IMG_1950.webp: HDMI-only HB_Boot menu reached the intentional
  safe halt on the original Apple TV, booted from the expendable USB stick.
- Photograph IMG_1952.webp: the EHCI/UHCI build also rendered the correct menu,
  but reported UHCI 0 / IR 0 / KBD 0 / HUB 0 and DMA GATE REJECTED.
  This is not evidence of a remote pairing fault.
- The next candidate reports both pool addresses, CR0, kernel image extent,
  boot-argument and device-tree addresses, and EFI map metadata. It displays
  paginated physical start, page count and attributes for every descriptor
  when the map metadata is valid. The preflight rejects before controller I/O
  if either DMA pool is unsafe; the original approval policy is unchanged.
  No storage or physical handoff path is linked. Physical USB/IR remains
  unqualified until the actual map is captured and the rejection resolved.

- IMG_1953.webp and IMG_1954.webp: both pools rejected with boot args overlap.
  CR0 0x13; kernel base 0x100000, reported extent 0xab000, linked end
  0x119000, boot args at 0x119000, tree 0x120000, memory map 0x122000.
  LoaderData descriptor at 0x100000 covers 0x23 pages, including both
  linked pools. The firmware aggregate extent includes metadata beyond
  the linked image. The revised gate uses the actual linked image extent
  for ownership and overlap, with the reported extent still a hard upper
  bound. All descriptor validation and runtime/metadata exclusions remain.
  The observed layout is a host regression fixture; USB/IR hardware
  operation remains pending.

- IMG_1955.jpeg / IMG_1956.jpeg: the corrected image extent passed the
  initial overlap check but the firmware map has runtime overlays at
  0x123000, 0x148000 and 0x173000 in a broad conventional descriptor.
  All are outside the image ending at 0x119000. DMA validation now
  rejects intersecting descriptors within the linked image, validates
  every descriptor's structure, and requires uninterrupted non-runtime
  LoaderCode/LoaderData coverage of the entire linked image. The DMA gate
  does not allocate or reclaim any outside memory. Native handoff planner
  remains separate and must reconcile these reservations before transfer.

## Resident G3 Mellivora (development)
Keyboard and hub were physically confirmed in the input-only menu.
The separate opt-in resident path retains the loader-owned USB pools and
input polling code below 64 MiB. A relocated guarded Mellivora kernel,
archive, RAM root and E820 map use a distinct validated window above
64 MiB. Overlapping descriptors always reserve memory; the allocator
requires exactly one conventional descriptor for every destination page.
The embedded kernel and live archive are checked against full SHA-256
digests and the archive's kernel copy. No disk or installer path is linked.
The old G1/G2 path cannot launch a G3 payload. G3 is experimental and
must pass a diskless integration test before hardware qualification.

G3 qualification: Mellivora Apple TV commit 2047bdf; host checks and Acer QEMU resident test passed (Lair prompt, USB help/mem/ls, install refusal, no disks attached). Physical Mach-O SHA256: 2815d26b540391b7cf3cf9422d90ce31329e5dd08b18df4ba67c7a2294788041. Apple TV G3 boot remains unqualified.
