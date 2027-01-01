# Operation Honey Bee — historical milestone notes

> This is an older QA checkpoint, not current release guidance. See [current maintenance and qualification policy](https://github.com/James-HoneyBadger/Project_Brassyn/blob/main/docs/ROADMAP.md).

Operation Honey Bee coordinates the experimental continuation of the 32-bit Windows NT 5.0 environment. Phoenix is the engineering effort; Honey Bee tracks prerequisites, qualification and dependencies between milestones. SP5–SP7 are project milestone names, not official Microsoft service packs or the community's Unofficial SP5.1.

| Milestone | Scope | Current disposition |
| --- | --- | --- |
| SP5 | Reproducible compatibility baseline using separately obtained updates | Prerequisite tests and extended kernel first boot recorded; full qualification open |
| SP6 | Original native runtime, diagnostics, servicing, and SDK infrastructure | R6 developer preview; qualification and automated build checks |
| SP7 | Hardware and driver research, language tools, and web/runtime experiments | Separate research with initial language and web prototypes |

See [current campaign status](STATUS.md) for the latest recorded evidence. SP5 was the immediate focus at this historical checkpoint.

## Order of work

1. Finish the SP5 baseline with independently reproduced offline installations, pinned inputs, exact version checks, reboot and rollback evidence. See the [SP5 qualification record](sp5/QUALIFICATION.md).
2. Qualify SP6 without adding features. Keep original installation media and previous guest checkpoints intact.
3. Advance SP7 in separate research environments. Qualify individual tools before combining them; do not treat obsolete browser experiments as suitable for public web use.

## Common release gates

- Identified source revision, reproducible build and checksum manifest.
- Documented input provenance, redistribution rights and dependency licenses.
- Two independent installations, twenty successful boots, rollback and recovery evidence.
- Single-processor and multiprocessor stress where applicable, resource measurements, and 24-hour endurance testing.
- Interrupted-write and durability checks for persistent storage changes.
- Explicit compatibility limits, open defects, and maintainer release approval.

A successful smoke test, a matching hash, or a development preview is not a complete service-pack qualification. All work is experimental, offline laboratory use only. Windows 2000 remains unsupported and insecure. Bring your own licensed Windows installation; no Microsoft media, keys, guest images or third-party patch binaries are distributed here.
