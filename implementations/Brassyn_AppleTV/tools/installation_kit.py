#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Owner-local Honey Badger Computer media preparation; regular files only."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re

import install_image as disk
import prepare_image as rescue

CHUNK = 64 * 1024**2


def pin(value, length=64):
    if not isinstance(value, str) or not re.fullmatch("[0-9a-fA-F]{%d}" % length, value):
        raise ValueError("invalid expected digest")
    return value.lower()


def file_sha(path):
    path = disk.regular(path)
    with path.open("rb") as f:
        return disk.digest(f, 0, path.stat().st_size)


def fingerprint(path):
    s = disk.regular(path).stat()
    return s.st_dev, s.st_ino, s.st_size, s.st_mtime_ns, s.st_ctime_ns


def backup_manifest(image, source_bytes, expected, algorithm="sha256"):
    """Seal acquisition only against an independently measured source digest."""
    image = disk.regular(Path(image))
    expected = pin(expected, 64 if algorithm == "sha256" else 32)
    if algorithm not in ("sha256", "md5"):
        raise ValueError("unsupported source digest")
    before = fingerprint(image)
    if image.suffix != ".raw" or source_bytes < 68 * 512 or source_bytes % 512 or before[2] != source_bytes:
        raise ValueError("expected exact measured source size in a .raw file")
    verified = image.parent / "VERIFIED.json"
    chunks = image.parent / "chunks.jsonl"
    if any(p.exists() or p.is_symlink() for p in (verified, chunks)):
        raise ValueError("backup manifests already exist; use a new directory")
    whole = hashlib.sha256()
    source = hashlib.new(algorithm)
    rows = []
    with image.open("rb") as f:
        offset = 0
        while offset < source_bytes:
            data = f.read(min(CHUNK, source_bytes - offset))
            if not data:
                raise ValueError("short backup")
            whole.update(data)
            source.update(data)
            rows.append(dict(offset=offset, bytes=len(data),
                             sha256=hashlib.sha256(data).hexdigest(),
                             md5=hashlib.md5(data).hexdigest()))
            offset += len(data)
        if f.read(1) or source.hexdigest() != expected:
            raise ValueError("backup does not match independently measured source")
        # Reject malformed or incomplete GPT before labeling this as verified.
        disk.read_gpt(f, source_bytes // 512)
    if fingerprint(image) != before:
        raise ValueError("backup changed during verification")
    # The completion record is intentionally written last.
    with chunks.open("x") as f:
        for row in rows:
            f.write(json.dumps(row) + "\n")
        f.flush()
        os.fsync(f.fileno())
    meta = dict(image=image.name, size=source_bytes, sha256=whole.hexdigest(),
                source_digest_algorithm=algorithm, source_digest=expected)
    with verified.open("x") as f:
        json.dump(meta, f, indent=2)
        f.write("\n")
        f.flush()
        os.fsync(f.fileno())
    return meta


def extract_partition(backup, name, output):
    """Extract exactly one validated GPT slice from an independently sealed backup."""
    source, _, rows = disk.verified_backup(Path(backup))
    if name not in ("Recovery", "OSBoot"):
        raise ValueError("only Recovery or OSBoot can be extracted")
    matches = [row for row in rows if row["name"] == name]
    if len(matches) != 1:
        raise ValueError("expected one matching partition")
    row = matches[0]
    if row["type"] != str(disk.RECOVERY if name == "Recovery" else disk.HFS):
        raise ValueError("unexpected partition type")
    offset = row["start"] * 512
    size = (row["end"] - row["start"] + 1) * 512
    output = Path(output)
    if output.exists() or output.is_symlink() or output.suffix != ".raw":
        raise ValueError("output must be new .raw file")
    before = fingerprint(source)
    with source.open("rb") as src:
        expected = disk.digest(src, offset, size)
        src.seek(offset)
        with output.open("xb") as dst:
            left = size
            while left:
                chunk = src.read(min(left, 1024**2))
                if not chunk:
                    raise ValueError("short partition read")
                dst.write(chunk)
                left -= len(chunk)
            dst.flush()
            os.fsync(dst.fileno())
    if fingerprint(source) != before or output.stat().st_size != size or file_sha(output) != expected:
        raise ValueError("source changed or extraction readback failed")
    return dict(name=name, bytes=size, sha256=expected, file=str(output))


def build_rescue(volume, output, volume_sha256, sectors):
    """Assemble a GPT recovery image and verify the exact owner-supplied HFS bytes."""
    volume, output = disk.regular(Path(volume)), Path(output)
    expected = pin(volume_sha256)
    if volume.stat().st_size != 64 * 1024**2:
        raise ValueError("expected a 64 MiB prepared HFS+ recovery volume")
    if output.suffix != ".img":
        raise ValueError("output must end in .img")
    with volume.open("rb") as f:
        if disk.read_at(f, 2, 2) not in (b"H+", b"HX") or disk.digest(f, 0, volume.stat().st_size) != expected:
            raise ValueError("recovery volume signature or checksum mismatch")
    manifest = output.with_suffix(".media.json")
    if manifest.exists() or manifest.is_symlink():
        raise ValueError("image manifest already exists")
    rescue.build(volume, output, sectors)
    with output.open("rb") as f:
        rows = disk.read_gpt(f, sectors)
        if (len(rows) != 1 or rows[0]["type"] != str(disk.RECOVERY)
                or rows[0]["start"] != rescue.PSTART
                or rows[0]["end"] != rescue.PSTART + rescue.PLEN - 1
                or disk.digest(f, rescue.PSTART * 512, rescue.PLEN * 512) != expected):
            raise ValueError("recovery image readback mismatch")
    meta = dict(state="RECOVERY_IMAGE_VERIFIED_NOT_BOOT_QUALIFIED",
                bytes=sectors * 512, sha256=file_sha(output),
                recovery_volume_sha256=expected)
    with manifest.open("x") as f:
        json.dump(meta, f, indent=2)
        f.write("\n")
    return meta


def verify_image(image, expected, size):
    image = disk.regular(Path(image))
    if image.stat().st_size != size or file_sha(image) != pin(expected):
        raise ValueError("image size or SHA-256 mismatch")
    return dict(state="BYTES_VERIFIED_NOT_BOOT_QUALIFIED", bytes=size, sha256=expected.lower())


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="action", required=True)
    b = sub.add_parser("backup-manifest", help="seal a copied disk against a source digest")
    b.add_argument("image", type=Path)
    b.add_argument("--source-bytes", type=int, required=True)
    g = b.add_mutually_exclusive_group(required=True)
    g.add_argument("--source-sha256")
    g.add_argument("--source-md5", help="legacy transfer check only; prefer SHA-256")
    e = sub.add_parser("extract-partition")
    e.add_argument("backup", type=Path)
    e.add_argument("name", choices=("Recovery", "OSBoot"))
    e.add_argument("output", type=Path)
    r = sub.add_parser("build-rescue")
    r.add_argument("volume", type=Path)
    r.add_argument("output", type=Path)
    r.add_argument("--volume-sha256", required=True)
    r.add_argument("--sectors", type=int, required=True, help="exact destination capacity in 512-byte sectors")
    v = sub.add_parser("verify-image")
    v.add_argument("image", type=Path)
    v.add_argument("--sha256", required=True)
    v.add_argument("--bytes", type=int, required=True)
    a = p.parse_args()
    if a.action == "backup-manifest":
        result = backup_manifest(a.image, a.source_bytes, a.source_sha256 or a.source_md5,
                                 "sha256" if a.source_sha256 else "md5")
    elif a.action == "extract-partition":
        result = extract_partition(a.backup, a.name, a.output)
    elif a.action == "build-rescue":
        result = build_rescue(a.volume, a.output, a.volume_sha256, a.sectors)
    else:
        result = verify_image(a.image, a.sha256, a.bytes)
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
