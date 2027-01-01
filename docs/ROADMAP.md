# HB Brassyn — maintenance and qualification

HB Brassyn explores 32-bit Windows 2000 while preserving compatibility with its original applications. The SP labels are independent project milestones, not Microsoft service packs. The project is free, noncommercial and intended for offline historical computing research.

| Milestone | Scope | Published materials |
| --- | --- | --- |
| SP5 | Reproducible, offline compatibility baseline with separately obtained updates | [Source recipe and qualification](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/v0.1.0) |
| SP6 | Original native runtime, diagnostics, servicing and SDK research | [R6 source-only developer preview](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp6-r6-dev-preview-20261223) |
| SP7 | Offline programming toolkit, native utilities and hardware research | [Current source release](https://github.com/James-HoneyBadger/Project_Brassyn/releases/tag/sp7-20261224-licensing-correction) · [Installation](sp7/INSTALL.md) · [Qualification](sp7/QUALIFICATION.md) |

Preserve the tested SP5 baseline and rollback evidence, the SP6 R6 dedicated source archive and all SP7 release artifacts. Report documented defects with the exact version, environment and reproduction steps. Corrections and compatibility fixes should be scoped, reversible and tested against representative existing applications. See [project status](STATUS.md) and [licensing](LICENSING.md).

## Maintenance and qualification gates

- Identified source revision, reproducible build and checksum manifest.
- Documented input provenance, redistribution rights and dependency licenses.
- One representative installation and normal boot; a reboot and a focused rollback check for system-level changes.
- Targeted compatibility and smoke tests; run endurance only when useful, capped at two hours.
- A focused interrupted-write or durability check when a storage change warrants it.
- Explicit compatibility limits, open defects, and my release approval.

For my hobby project, I use proportionate, targeted testing. A successful build, one normal boot (and one reboot for system changes), representative existing Windows 2000 applications, and a focused smoke test are normally sufficient. Check rollback once when an installer or kernel change warrants it. Run a soak test only for changes where it is useful, for no more than two hours; reuse prior passing evidence and do not repeat unaffected suites. Longer campaigns, repeated installations, large boot series and exhaustive stress matrices are not routine release requirements. Record known limitations and move on. All work is experimental, primarily for offline laboratory use; network experiments remain isolated and restricted. Windows 2000 remains unsupported and insecure. Bring your own licensed Windows installation; no Microsoft media, keys, guest images or third-party patch binaries are distributed here.

