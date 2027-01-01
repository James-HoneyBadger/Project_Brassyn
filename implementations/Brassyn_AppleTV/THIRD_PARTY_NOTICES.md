# Honey Badger Computer — licensing and third-party notices

Honey Badger Computer is the umbrella project; HB_Boot remains the native boot
manager. Project stewardship does not transfer copyright or change grants.
The existing repository and integrated platform code are GPL-3.0-only;
see LICENSE and docs/provenance.md. No MIT relicensing is implied.

- Mellivora/OS: retain GPLv3, legacy MIT grants and its upstream notices.
- Vega/OS: the incorporated Apple TV platform layer is GPL-3.0-only.
  The separate Vega payload is historical and not a current boot target; preserve exact historical release licenses and notices.
- HB BASIC: the historical Apple TV interpreter is not a current boot target and carries GPLv3. Preserve upstream credits
  and confirm all interpreter dependencies before publishing binaries.
- HB Brassyn: optional owner-local configuration; each enhancement,
  utility and driver retains its own terms. No Windows files are granted
  a license by this project.
- NTATV v1.1 (DistroHopper39B) and FreeLoader (ReactOS contributors):
  https://github.com/DistroHopper39B/NTATV and https://reactos.org/.
  FreeLoader includes GPL-2.0-or-later code; verify exact release source,
  per-file licenses and corresponding-source obligations before bundling.
  Until then NTATV and its drivers are user-supplied, not distributed here.
- Apple firmware, recovery files, original OS, Microsoft Windows 2000,
  product keys, install images and private disk backups: excluded from
  public releases. Users must supply their own lawfully licensed media.

A separate native boot handoff does not by itself relicense the loaded
program. Audit code linked into each binary and ship its exact license,
notices and applicable corresponding source before publication.

Honey Badger Computer is independent and not endorsed by Apple, Microsoft, ReactOS
or NTATV. Apple TV and Windows are used solely to identify compatibility.
No Apple or Microsoft logos are used as project branding.

This public preview includes GPL-3.0-only project source and synthetic test tools, not linked third-party payloads, NTATV binaries, any Apple or Microsoft binaries, or a bootable disk image. Any future binary or installer release remains gated on component license review and qualification.
