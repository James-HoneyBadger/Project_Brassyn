#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Refresh an independently cloned, private Apple TV disk image.

The tool accepts regular files only. It never creates a flash command or
opens a device. It deliberately retains the exact qualified GPT geometry.
The output manifest means offline extent verification, not physical boot.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import stat

import install_image as base
import installer_preflight as audit


def digest(path):
    h = hashlib.sha256()
    with base.regular(path).open("rb") as f:
        while block := f.read(4 * 1024 * 1024):
            h.update(block)
    return h.hexdigest()


def refresh(original, clone, manifest, osboot, ntfs, osboot_sha, ntfs_sha, result):
    original, clone, manifest, osboot, ntfs = map(base.regular, (original, clone, manifest, osboot, ntfs))
    inputs = (original, manifest, osboot, ntfs)
    if clone.stat().st_nlink != 1 or any(os.path.samefile(clone, x) for x in inputs):
        raise ValueError("candidate must be a distinct, singly-linked regular file")
    if result.exists() or result.is_symlink():
        raise ValueError("output manifest already exists")
    pending = result.with_name(result.name + ".pending")
    if pending.exists() or pending.is_symlink():
        raise ValueError("pending manifest already exists")
    meta = json.loads(manifest.read_text())
    if not meta["include_brassyn"] or meta["image_bytes"] != 312581808 * 512:
        raise ValueError("not the pinned 160 GB private profile")
    rows = {r["name"]: r for r in meta["partitions"]}
    replacements = [("OSBoot", osboot, osboot_sha), ("HB Brassyn NTFS", ntfs, ntfs_sha)]
    for name, path, sha in replacements:
        row = rows[name]
        if path.stat().st_size != (row["end"]-row["start"]+1)*512 or digest(path) != sha:
            raise ValueError("replacement size or SHA-256 mismatch: " + name)
    # Confirm we are about to modify only a fully verified offline clone.
    if original.stat().st_size != clone.stat().st_size:
        raise ValueError("clone geometry mismatch")
    audit.check(clone, manifest)
    with clone.open("r+b") as out:
        for name, path, sha in replacements:
            row = rows[name]
            out.seek(row["start"]*512)
            h = hashlib.sha256()
            with path.open("rb") as src:
                while block := src.read(4*1024*1024):
                    h.update(block)
                    out.write(block)
            if h.hexdigest() != sha:
                raise ValueError("input changed during staging: " + name)
            meta["partition_sha256"][name] = sha
        out.flush()
        os.fsync(out.fileno())
    with pending.open("x") as f:
        json.dump(meta, f, indent=2)
    report = audit.check(clone, pending)
    # Keep a failed candidate explicitly unverified and never overwrite a manifest.
    with result.open("x") as f:
        json.dump(meta, f, indent=2)
    pending.unlink()
    clone.chmod(stat.S_IRUSR)
    return report


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ("original", "clone", "manifest", "osboot", "ntfs"):
        p.add_argument(name, type=Path)
    p.add_argument("osboot_sha")
    p.add_argument("ntfs_sha")
    p.add_argument("result", type=Path)
    a = p.parse_args()
    print(json.dumps(refresh(**vars(a)), indent=2))


if __name__ == "__main__":
    main()
