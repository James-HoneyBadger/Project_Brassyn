# HB Brassyn — milestone roadmap

I want to extend 32-bit Windows 2000 while keeping existing applications working. My SP numbers are Brassyn research milestones, not official Microsoft service packs or the community's Unofficial SP5.1.

I've decided that **SP10 will be the golden release of HB Brassyn**. After SP10, I intend to limit changes to bug fixes and necessary corrections. This is still my personal, noncommercial hobby project.

| Milestone | Scope | Current disposition |
| --- | --- | --- |
| SP5 | Reproducible compatibility baseline using separately obtained updates | Complete staged guest rehearsal and checkpoint recovery passed; [v0.1.0 source release](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/v0.1.0) published December 19 |
| SP6 | Original native runtime, diagnostics, servicing, and SDK infrastructure | [SP6 R6 source-only developer preview](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp6-r6-dev-preview-20261223) published December 23; focused guest installation/reboot, 500 resource rounds, 22/22 expanded native I/O checks, reboot and representative application checks recorded; reviewed QA candidates passed hosted CI, including isolated 67-path source-only build and lab-fixture compilation; all 82 engineering paths match recorded native-tested source; 67-path source-only candidate digest-checked and released; native Acer regression, endurance, reboot/resource and sandbox/exit tests passed |
| SP7 | Offline development toolkit, native utilities and hardware research | [SP7 source release](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp7-20261224-licensing-correction) published; [qualification results](sp7/QUALIFICATION.md) |
| SP8 | Web and multimedia compatibility | Active research and qualification; not released |
| SP9 | Extended application and hardware compatibility | Planned; development deferred until SP8 is finished |
| SP10 | Integrated workstation and final feature milestone | Planned golden release; development deferred until SP9 is finished |

## SP8 — finish what I've started

My immediate priority is to finish SP8. I want Mypal 78 and Chromium 150 qualified independently on Brassyn, using fresh disposable guests, with working AC'97 audio and the native Cirrus display driver where appropriate.

- Play my entire 8:30 SP7 showcase through YouTube/RetroMode at fixed 360p, checking actual resolution, playback continuity and audio/video synchronization.
- Record browser-specific limitations rather than assuming that a successful local video test or endpoint screenshot establishes sustained synchronized online playback.
- Verify clean shutdown, overlay integrity, original application compatibility and the source-only release package.
- Finish and publish SP8 before beginning development on SP9 or SP10.

See the [SP8 playback qualification record](https://github.com/James-HoneyBadger/Project_Brassyn/blob/research/sp8-compatibility-roadmap/docs/sp8/PLAYBACK-QUALIFICATION.md) for current research evidence.

## SP9 — extended application compatibility

Once SP8 is released, I want to see what other 32-bit applications I can get running without sacrificing compatibility with the original operating system.

- Extend my Phoenix Win32 runtime and compatibility diagnostics, prioritizing actual missing APIs in representative applications (Kernel32, User32, Winsock, synchronization and related interfaces).
- Investigate USB storage, audio and display driver compatibility. Test specific hardware rather than promising universal support.
- Evaluate newer compatible Python, SQLite and Git versions and additional GNU-style tools, including nano, awk, curl and wget. Keep existing versions available where necessary.
- Evaluate support for additional document, archive and image formats.
- Improve browser and multimedia performance where SP8 evidence warrants it.
- Check representative legacy Win32 applications, file operations and driver or runtime changes against the established baseline.

These are research targets, not claims of existing compatibility. I'll keep changes scoped, reversible where practical, and document anything that turns out not to be feasible on NT 5.0.

## SP10 — golden release

I want SP10 to bring the useful parts together into a coherent offline workstation, not turn Windows 2000 into another operating system.

- A unified local build and installation process with selectable components, dependency checks and rollback.
- A native HB Brassyn Control Center for launching tools, inspecting configuration and viewing diagnostics.
- A local package and dependency manager, with provenance and checksum verification.
- An integrated programming workflow using the qualified languages, editors, compilers and version-control tools.
- Native file and archive management, a multimedia player and system monitoring tools.
- Documented, restricted host-assisted networking for isolated experiments, without implying safe general internet use.
- Targeted physical hardware qualification where I have suitable equipment, alongside the established QEMU/KVM configuration.
- Performance tuning, accessible documentation, system requirements based on actual tests, and a final integrated compatibility and recovery check.

I will keep the core familiar: genuine 32-bit Windows 2000 Professional, not an XP conversion, a replacement kernel or a separate operating system. Any feature that would compromise that objective or turn this into an unnecessarily large project can be left out.

Once I release SP10, I'll consider the feature set finished. Later maintenance will be for bugs and necessary corrections only.

## Order of work

1. Preserve the tested SP5 offline baseline, source-only release, selected versions, boot and rollback evidence. See my [SP5 qualification record](sp5/QUALIFICATION.md).
2. Preserve the qualified [SP6 R6 source ZIP](https://github.com/James-HoneyBadger/Project_Brassyn/releases/download/sp6-r6-dev-preview-20261223/Project-Brassyn-SP6-R6-source.zip) and [SHA-256 checksum](https://github.com/James-HoneyBadger/Project_Brassyn/releases/download/sp6-r6-dev-preview-20261223/SHA256SUMS). The dedicated archive contains 67 authorized GPL-3.0-only project source files and five supporting files. GitHub-generated source archives refer to the public repository baseline, not this payload.
3. Preserve SP7 and its source-only release and qualification evidence.
4. Finish SP8 qualification and release preparation.
5. Begin SP9 only after SP8 is released; qualify and release it separately.
6. Begin SP10 only after SP9 is released; finish the golden release and move to maintenance.

## Common release gates

- Identified source revision, reproducible build and checksum manifest.
- Documented input provenance, redistribution rights and dependency licenses.
- One representative installation and normal boot; a reboot and a focused rollback check for system-level changes.
- Targeted compatibility and smoke tests; run endurance only when useful, capped at two hours.
- A focused interrupted-write or durability check when a storage change warrants it.
- Explicit compatibility limits, open defects, and my release approval.

For my hobby project, I use proportionate, targeted testing. A successful build, one normal boot (and one reboot for system changes), representative existing Windows 2000 applications, and a focused smoke test are normally sufficient. Check rollback once when an installer or kernel change warrants it. Run a soak test only for changes where it is useful, for no more than two hours; reuse prior passing evidence and do not repeat unaffected suites. Longer campaigns, repeated installations, large boot series and exhaustive stress matrices are not routine release requirements. Record known limitations and move on. All work is experimental, primarily for offline laboratory use; network experiments remain isolated and restricted. Windows 2000 remains unsupported and insecure. Bring your own licensed Windows installation; no Microsoft media, keys, guest images or third-party patch binaries are distributed here.

