# Qualification log

> Historical laboratory record. Earlier pending or failed results refer to their recorded test dates, not the current release. See [current validation and physical status](validation.md) and the [public source preview](../README.md). Original hardware and private engineering material remain protected.

> Historical research record. The current project is Honey Badger Computer, a two-OS system. See [current status](validation.md) and [installation policy](installer.md); this record is not deployment guidance.

## 2026-12-26 — development prototype

- GCC/G++ freestanding IA-32 builds: HDMI-only, gated UHCI, and emulator-only input.
- Host tests: menu selection, all OS handoffs disabled, Apple IR report
  decoding through menu navigation, remote ID isolation, bounded HID/hub
  descriptors, framebuffer capacity/pitch canaries, deterministic Mach-O
  structure and malformed input rejection: pass.
- No physical hardware boot, IR receiver test, media modification, or
  original disk access performed.
- Acer, diskless QEMU synthetic boot: ten exact framebuffer comparisons
  passed (720p safe menu; 480p incompatible controller and invalid DMA map;
  480p real emulated UHCI keyboard menu, selection, details, repeated select
  with no launch, back, diagnostics, and back). All pitch padding matched.
- `docs/menu-720.png` is generated from the host reference framebuffer,
  which was compared byte-for-byte against the actual guest output.
- Local and Acer builds had identical SHA-256 digests:

  | Image | SHA-256 |
  | --- | --- |
  | mach_kernel | `963204ceb4f3e3eb7fc066ddc457a50adaee5d18917b813b264b3d99ca6a3ca6` |
  | mach_kernel.input | `b338240a5291719b16428ff290c09e59d67908d901aa5f757480757226d811f0` |
  | mach_kernel.usb-qemu | `e02a23d9d0257def48fec78c831084cb0ec21834d4779ab61670d9dea777870d` |

These are prototype results, not a release or security certification.
Physical USB routing, the Apple-supplied loader and IR receiver,
high-speed EHCI, storage and the OS boot adapters remain unqualified.

## 2026-12-26 — read-only storage / adapter inspection

- Added explicit emulator-only `mach_kernel.storage-qemu`, constrained to
  direct-root USB BOT mass storage and 512-byte sectors. Only READ
  CAPACITY(10) and single-sector READ(10) commands are generated. No writes,
  physical storage path, ATA or filesystem access. Link isolation check
  confirms Reader and inspector are absent from physical input/menu ELF.
- Host tests passed: descriptors, packet toggles, capacity/LBA bounds,
  CSW success/tag/failure handling, nine catalog cases (valid, foreign,
  bad CRC, overlap, duplicate, out-of-range, bad payload CRC, malformed
  Mach-O entry with valid CRC, bad Mellivora guard with valid CRC).
- Existing local Vega Apple TV prototype Mach-O envelope passed the
  same inspection. Other fixture headers do not represent actual
  bootable OS binaries; both BASIC and NTATV remain ABI-pending.
- Acer QEMU: 26 exact framebuffer comparisons passed, including legacy
  input with a disk it ignores, valid catalog, each adapter details page,
  repeated selection without launch, USB detach clearing catalog status,
  malformed/foreign media and invalid DMA map. Four read-only fixture
  files compared byte-for-byte unchanged. No disk passthrough.
- Local/Acer build hashes match:

  | Image | SHA-256 |
  | --- | --- |
  | mach_kernel | `38e45382b19ca240c4ddebca7f0ecf0ef87cb3f4b58c7b9154442c2b83bce8c8` |
  | mach_kernel.input | `fcb94d2acd2b62d13172ab2d182f9c255b4bea7644296654de4b3f8d4e41b67e` |
  | mach_kernel.usb-qemu | `916a27496e59c231853378a2c7249493c80a2337cdc2fa195ada195f88484094` |
  | mach_kernel.storage-qemu | `78bb83e10f4ee05de24891080a13a62072bcd3a6e54aac02d6e1756aa61fbaa0` |

Next: partition/filesystem reader for disposable recovery media,
full payload verification and target-specific relocation/transfer
contracts. No OS handoff or physical receiver, USB or EFI boot tested.
The original Apple TV drive and imaging media were not accessed.

## 2026-12-26 — 0.3 complete verification and native handoff

- Host tests pass: SHA-256 known vector, independent Python hashlib
  fixture digests, full late-sector tampering (not just header),
  catalog range and checksum rejection, valid and mismatched complete
  MVAR with valid SHA-256, per-target format validation, EFI planner
  (overlaps, holes, runtime, fixed conflicts, protected metadata, E820).
  Link isolation checks show no storage/transfer code in physical
  builds and no transfer code in the inspection-only images.
- Acer isolated QEMU: positive native Mach-O fixture and guarded
  Mellivora fixture, late-sector corruption refusal, matching-digest
  but mismatched embedded kernel refusal, BASIC and NTATV
  verified/ABI-pending without execution. Native fixtures check that
  PIIX3 UHCI PCI bus mastering is disabled before their entry markers.
  The first press never transfers. All fixture images stayed unchanged.
- Actual Vega/OS SuperDeluxe HDMI-only native image (28,672 bytes;
  SHA-256 `9ee53a6d86b3ea7d417ea066558ba2a18ceedda74e8c364f77d958c4473adb78`)
  was loaded from the generated read-only USB media, fully verified,
  and entered through the relocated thunk. All 1,290,240 framebuffer
  bytes at 640x480 including pitch padding matched the direct-boot host
  reference; header and new boot argument image size matched.
- Actual Mellivora experiment's 507-byte guarded entry assembled
  independently with NASM (SHA-256
  `4be730432191f306a30cd921e7d6968e85dd7d7b7aea5f1e2788a958f8248857`)
  and a matching synthetic MVAR reached V1OK, verified kernel and
  archive copies and first green stripe pixel. This is actual guard
  code, **not** the full Mellivora kernel/live archive or runtime.
- 26 previous UI/USB/catalog framebuffer regressions passed again.
  Eight handoff test disk files and four regression disk files were
  byte-for-byte unchanged. No physical disk or hardware boot used.
- Local and Acer handoff image SHA-256:
  `2ed61974b1b5136fa7e585e372fb718ff679cdb8dd5f661e0cd8ac75b6520143`
  (106,496 bytes). All five build hashes matched.

No actual Apple TV drive or rescue imaging accessed, no other project
branch modified, no release. Remaining gates: authenticated payload
policy, real recovery-volume read-only storage, full Mellivora payload
qualification and throughput, BASIC/NTATV ABIs, physical HDMI/IR/USB.

## 2026-12-26 — 0.4 complete Mellivora payload and additional adapters

- Host and Acer `make check` passed. Added bounded READ(10) batches
  (max 32 sectors), UHCI DMA-chain short/error checks, burst bounds and
  fail-latch tests, distinct BASIC tag and strict NTATV mapped PE checks.
  Non-handoff and physical builds still have no executable transfer
  code. The inspection-only build does not enable batch DMA.
- Built actual Mellivora/OS `experiment/apple-tv-1` at
  `f6afc77138304d217b8b3e67f33ecd4e5b467a36` in an isolated clone
  with `KERNEL_DEFINES=-DATV1_HANDOFF_PROBE=1`. Preflight verified 316
  MVAR entries. From read-only USB through HB_Boot, the actual full
  3,030,512-byte kernel and 11,162,744-byte live archive reached the
  specified memory addresses, exact byte-for-byte RAM readback passed,
  V1OK was present, and the green framebuffer marker matched.
  The guard deliberately halts before runtime initialization.
  Kernel SHA-256:
  `7e59b160882d7b88ecc7ce81f21a65443bff8b66cdbc94b60f01e374a9247781`;
  archive SHA-256:
  `31b82f3b1a2d88939f5bc839bf77e5eaf03a2963a91b78e55fff53bfb70f12fa`.
- HB BASIC native-entry fixture qualified: proposed HBBATV1G tag,
  fixed Mach-O ABI, bootargs, whole-image copy and DMA-off entry marker.
  An otherwise valid Vega image is refused under BASIC's target ID.
  Actual Apple TV BASIC interpreter executable not located; no READY
  prompt or BASIC interpretation was claimed.
- NTATV v1.1 actual owner-provided `freeldr.sys`, 379,392 bytes,
  SHA-256
  `3bcf921e284cd7419768319f5ff1d7461cabbf902b3d586c17fa76d23ff64b36`.
  Separate NTATV adapter mapped 375,296 exact bytes at 0x110000,
  verified the 17,921-byte zero-filled tail, updated bootargs, and
  reached EIP=0x110204, EAX=0x0F001000. The hardware breakpoint
  prevented any FreeLoader instructions executing. A synthetic
  PE-envelope fixture passed the same test; malformed/wrong envelopes
  were refused. Does not establish Windows boot/runtime, actual EFI
  map semantics, or NTATV IDE mapping.
- The actual Vega/OS SuperDeluxe framebuffer test and all corruption
  refusal/confirmation tests passed again, as did the menu/USB
  framebuffer regressions. Eleven handoff fixture media
  files remained byte-for-byte unchanged. Handoff image, 192,512 bytes,
  identical local and Acer SHA-256:
  `d25cb6934bd592cf7aa0c83fc56f32eddb5e9ab40ae058ee5c5ac5d496ac0f78`.
- No physical Apple TV, original drive, rescue medium, Windows VM disk,
  or unrelated branch accessed for these tests. No proprietary images
  are checked into the repository. No release.

Remaining: actual bare-metal HB BASIC payload; Mellivora controlled
initialization and interactive runtime; NTATV firmware/disk behavior
on expendable media; authenticated payload policy and real recovery
volume reader; physical hardware qualification.

## Catalog-selected persistent G3 (QEMU only)

The opt-in `build/mach_kernel.g3-multiboot-qemu` selects G3 directly
from the internal ATA catalog, checks both extents and the embedded
kernel match before entering the resident runtime. G1/G2 fallback is
disabled for this menu entry. The disk callback accepts only marked
512 MiB HBFS slices on disposable 2 GiB GPT fixtures (or the existing
standalone fixture); no original-drive write path is enabled. The
combined build keeps EHCI disabled because the legacy adapters only
quiesce UHCI. Real Apple EFI overlay maps are still a separate gate
for legacy native handoffs.

Acer qualification uses `HBBOOT_COMBINED=1` with
`test/qemu_persistent.py MELLIVORA_SOURCE CATALOG`. Optional
`HBBOOT_VEGA_FRAME` (640x480 expected framebuffer) and
`HBBOOT_BASIC_LOG` (symbol address from the matching QEMU BASIC ELF)
exercise the actual legacy adapters from the same catalog. Use the
emulator-specific BASIC binary for interactive input, not the physical
USB binary. No proprietary payload or image is committed.

Physical installation and Windows desktop qualification remain separate
steps; Windows GUI Setup currently requires the owner's local product
key entry. Do not install to the original drive in this experiment.

2026-12-27 Acer results: combined Vega exact framebuffer, BASIC PRINT 2,
full disk unchanged after Vega/BASIC, native HBFS write/read and fresh
boot readback, all non-HBFS sectors unchanged, strict fsck clean.
`make check` passed (14 Python tests plus native check targets).
Combined loader SHA-256:
`4c69f9f221c7338259689627e464644a539a1cd8a9da2429e6629ddb78505e2e`.

### Full-size hybrid fixture (2026-12-27)

Persistent G3 now also accepts the synthetic 312581808-sector hybrid
layout, only if the exact sector-34 emulator marker and HBFS partition
marker are both present. The GPT range and HBFS superblock checks remain
mandatory. This remains a QEMU research binary, not a physical installer.
Acer full-size fixture: all three native adapters passed, G3 file
survived a fresh boot, strict fsck passed, and allocated Windows partition
data matched the untouched synthetic source. Actual NTATV reached its
entry with correct bootargs, entered FreeLoader C startup and reached
Windows 2000 graphical CHKDSK; disk check completed and requested restart.
Windows desktop and physical EFI boot are not qualified. GUI Setup in the
separate private VM is awaiting successful licensed key validation.
No original disk access, proprietary image commits or releases.

After CHKDSK restart, the same overlay reached the Windows graphical
startup and reproduced LSASS invalid SID (0xC0000078). A completed
Setup image must replace the incomplete trial Windows volume; no
security database or licensing bypass was attempted.

### Completed private Windows Setup (2026-12-27)

Licensed Windows 2000 Professional Setup completed in the isolated Acer
VM; first reboot and desktop login passed, followed by normal shutdown.
Offline source geometry and relocated NTFS/FAT boot-sector readbacks
passed. The completed SYSTEM hive uses the lowercase filename on NTFS;
case-sensitive extraction was corrected. Both C: and D: MountedDevices
aliases and their volume GUID mappings were relocated and read back.
Full combined fixture assembly and NTATV desktop boot are pending.
No original drive access or proprietary files committed.

### Combined Windows desktop milestone (2026-12-27)

The private 312581808-sector hybrid fixture passed complete NTFS and
FAT32 partition checksum readback and GPT validation. Acer booted it
using the combined G3 manager in QEMU with a separate QCOW2 overlay,
no network adapter, and no physical disks attached. HB_Boot selected
the actual NTATV adapter; FreeLoader displayed its Windows 2000 entry
in the synthetic HDMI framebuffer, then Windows graphical startup
completed to Administrator login and the Explorer desktop. Notepad
launched successfully. The previous LSASS invalid SID failure did
not recur. This qualifies the installed Windows 2000 boot path in
the synthetic environment, not physical Apple TV boot or the complete
Brassyn enhancement package. All proprietary images and screenshots
remain private. Original internal drive untouched.

### Physical controller discovery (2026-12-27)

Added an independent physical PCI storage probe (bus zero, configuration
readback only). It does not link ATA, USB, filesystem, DMA-start or OS
handoff routines; it restores the PCI configuration selector and halts.
No device command, BAR or disk data is written. Build:
`make build/mach_kernel.physical-probe`.
Acer QEMU without attached disks: probe booted, displayed Intel 7010:8086
IDE function 1 and BAR values, then safe halt. The actual Apple TV needs
a photograph of the same screen before adapting ATA addressing.
A private 128 MiB recovery USB fixture was built and hashed from a copy
of the previously bootable HFS volume, not from a physical disk.
The combined QEMU-only guard remains unchanged; do not flash the full
hybrid fixture onto the internal disk or mistake it for USB Windows boot.

Private Brassyn SP7 enhancement media (existing owner-held Python,
Perl, GNU utilities, Lua, Duktape and kernel/hardware probes) was staged
on Acer for a separate QCOW2 test boot with an emulated read-only CD.
Windows reached the login and desktop; enhancement qualification is
pending. No proprietary artifacts, key, or Windows binaries in Git.
Physical Windows requires a qualified boot-storage path; no internal
write authorization is implied by this diagnostic.

### Actual Apple TV PCI probe (2026-12-27)

Owner supplied a photograph of the physical HB Anarchy PCI probe,
showing successful safe halt, no disk I/O, one storage function:
BDF 00:1f.1, ID 0x27df8086, class/revision 0x01018f02,
command 0x0005, BAR0 0x2059, BAR1 0x2065, BAR2 0x2051,
BAR3 0x2061, BAR4 0x2041, BAR5 0x0000.
Both IDE channels report native mode. Decode I/O BARs by masking
the low two bits; primary command block 0x2058, control block
0x2064 (alternate status/device control at 0x2066);
secondary command block 0x2050, control block 0x2060 (register
0x2062); bus-master base 0x2040, not used for initial PIO.
The existing legacy QEMU task-file transport must not be used as-is.
Controller enumeration is physically verified; drive identity, sector
reads, writes, and physical NTATV handoff remain unqualified.
Do not access the original drive until explicitly authorized.

### Native ATA read-only candidate (2026-12-27)

Independent `ata_ro` transport uses the actual Intel PCI gate and
primary native task file; rejects unexpected ID, mode, BARs, disabled
I/O, or active bus-master DMA. Only IDENTIFY DEVICE and READ SECTORS
EXT commands exist; no data-output callback, disk writes, flush,
reset, DMA start, or filesystem mount. Device-control nIEN and
task-file setup are volatile register writes only. No automatic
secondary/slave probing. Sticky errors stop further commands.
Host tests exercise the native addresses, reject invalid gate
inputs, and enforce allowed commands/bounds. Acer QEMU variant
using legacy emulated I/O read four synthetic sectors twice,
matched their expected CRCs and left the disk image unchanged.
Full make check passed, including 14 Python tests.
The physical candidate is not yet tested on the Apple TV.
It displays model, sector count and CRCs for sectors 0, 1, 2 and
the last sector on two read passes. Compare to the verified backup
privately before claiming physical read qualification.
No original disk writes or mount. This is not an installer.

### Native ATA physical read qualification (2026-12-27)

Owner photograph of the ATA read-only candidate (422e566) shows PCI
gate PASS, primary master SAMSUNG HM160JC, 312581808 sectors,
and REPEAT MATCH / SAFE HALT. All four displayed CRC32 values
(LBA 0, 1, 2, and final LBA) independently match the corresponding
sectors of the verified original-drive backup. Both read passes
completed. This qualifies native PCI ATA IDENTIFY and sampled
LBA48 PIO reads on the physical Apple TV for this controller/disk.
No media writes, mounts, or full-drive read qualification; physical
persistent storage and multiboot handoffs remain unqualified.

### Physical GPT discovery candidate (2026-12-27)

Extended the qualified read-only native ATA probe with a separate GPT
diagnostic build, validating both headers, both complete entry tables,
CRC32, bounds, duplicate unique IDs and overlapping extents before
exposing partitions. Multiple partitions of the same type are allowed.
Reports stock layout versus presence of an HB catalog partition; does
not mount or load a catalog or modify any sector.
Host negative tests passed; full make check passed (14 Python tests).
Acer QEMU with a synthetic full-size stock-geometry snapshot displayed
EFI, Recovery, OSBoot and Media, GPT BOTH COPIES PASS and NO HB CATALOG.
GPT spans unchanged. Physical candidate ready for owner USB test.
No physical disk writes or internal OS handoff enabled.

### Physical GPT qualification (2026-12-27)

Owner photograph of diagnostic build 0ab09f5 on the physical Apple TV
shows repeat sector CRC match, GPT BOTH COPIES PASS, count 4,
NO HB CATALOG - STOCK DISK, and SAFE HALT - NO MEDIA WRITES.
Reported inclusive ranges (EFI 40-69671, Recovery 69672-888823,
OSBoot 888824-2732015, Media 2732016-312319663) match the independently
parsed verified backup. Native read-only GPT header and complete
partition-table validation is qualified on this original disk.
Filesystem mount, payload reads within installed HB partitions,
physical writes and internal multiboot are not yet qualified.

### Physical internal catalog menu candidate (2026-12-27)

New independent physical target uses the qualified native ATA PIO
reader and both-copy GPT validation before accepting exactly one HBU
payload partition. Stock disk yields no catalog; invalid GPT and
duplicate catalog partitions fail closed. The menu reads catalog
metadata, permits only G3 RAM boot after full staged SHA-256 and
archive/kernel consistency checks, and leaves the other three entries
ABI-pending. No disk callback is supplied to G3. The physical target
does not link persistent ATA, the writable PIO class, native relocation
or NTATV launch; the combined QEMU targets remain separate.
Dreadnought cross-built physical and QEMU variants, passed native ATA,
GPT and partition host tests, and verified link exclusions. Private
128 MiB USB image checksum verified. Acer remote execution timed out;
new QEMU boot and full Brassyn qualification remain pending.
Physical menu discovery and internal EFI boot not yet qualified.
No original disk writes, mounts or installer execution.
