#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Stage real HBU payloads and an HBFS volume in private regular files only."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import uuid
import zlib
import install_image as base

HBFS_BYTES = 512 * 1024**2
HBFS_TYPE = uuid.UUID("b9049e51-a74e-44b3-9a3c-1362a1f96e40")
PAYLOAD_TYPE = uuid.UUID("62569003-23ff-487e-8953-1a5ddbb004ee")
NAMES = ("kernel", "archive", "ntatv")
LIMITS = (4, 12, 16)

def target_mode(target, include_brassyn):
    return "valid" if target == 0 or (target == 3 and include_brassyn) else "absent"

def catalog(files, pins, include_brassyn=False):
    """HBBOOT2 relative-LBA catalog; bytes authenticated by external pins."""
    data = {}
    names = NAMES if include_brassyn else NAMES[:-1]
    if set(pins) != set(names) or files.get("vega") is not None or files.get("basic") is not None or (not include_brassyn and files.get("ntatv") is not None):
        raise ValueError("only Mellivora and optional private Brassyn payloads with exact hashes are accepted")
    for name, limit in zip(names, LIMITS):
        path = base.regular(files[name])
        if not 0 < path.stat().st_size <= limit * 1024**2:
            raise ValueError("invalid payload size: " + name)
        raw = path.read_bytes()
        if hashlib.sha256(raw).hexdigest() != pins[name]:
            raise ValueError("payload hash mismatch: " + name)
        data[name] = raw
    head = bytearray(512)
    head[:8] = b"HBBOOT2\0"
    targets = ((1, "kernel"), (4, "ntatv")) if include_brassyn else ((1, "kernel"),)
    struct.pack_into("<II", head, 8, 2, len(targets))
    payload = bytearray()
    def extent(name):
        raw = data[name]
        lba = 1 + len(payload)//512
        payload.extend(raw.ljust((len(raw)+511)//512*512, b"\0"))
        return struct.pack("<II", lba, len(raw)) + hashlib.sha256(raw).digest()
    for i, (target_id, name) in enumerate(targets):
        at = 32 + i*88
        struct.pack_into("<I", head, at, target_id)
        head[at+4:at+44] = extent(name)
        if i == 0:
            head[at+44:at+84] = extent("archive")
    struct.pack_into("<I", head, 16, zlib.crc32(head))
    return bytes(head+payload)

def layout(original, sectors, catalog_bytes):
    """Partition-relative addressing, no guessed Windows partition offsets."""
    efi, recovery, boot, reserved = base.plan(original, sectors)
    boot.update(id=original[2]["id"], flags=original[2]["flags"])
    cursor = reserved["start"]
    def part(kind, name, count):
        nonlocal cursor
        if count <= 0 or cursor+count-1 > reserved["end"]:
            raise ValueError("insufficient disk space")
        row = dict(type=str(kind), id=str(uuid.uuid4()), start=cursor,
                   end=cursor+count-1, flags=0, name=name)
        cursor = (row["end"]+1+base.ALIGN-1)//base.ALIGN*base.ALIGN
        return row
    if catalog_bytes <= 512 or catalog_bytes % 512:
        raise ValueError("invalid catalog size")
    payload = part(PAYLOAD_TYPE, "HBU Payloads", catalog_bytes//512)
    hbfs = part(HBFS_TYPE, "Mellivora HBFS", HBFS_BYTES//512)
    remaining = reserved["end"]-cursor+1
    if remaining <= 0:
        raise ValueError("no remaining reserved space")
    future = part(base.RESERVED, "HBU Reserved", remaining)
    return [efi, recovery, boot, payload, hbfs, future]

def build_hbfs(repo, output):
    """Use the existing Mellivora filesystem writer, never a physical disk."""
    if output.exists() or output.is_symlink() or output.suffix != ".img":
        raise ValueError("new HBFS image required")
    with output.open("xb") as f:
        f.truncate(HBFS_BYTES)
    script = """
import pathlib, sys
sys.path.insert(0, sys.argv[1])
import populate
fs = populate.FSImage(sys.argv[2], version=4)
fs.create_subdir("home")
fs.add_file("welcome.txt", b"Mellivora Apple TV persistent storage candidate.\\n", directory="home")
fs.finalize()
"""
    subprocess.run([sys.executable, "-c", script, str(repo), str(output)], check=True)
    subprocess.run([sys.executable, str(repo/"tools/fsck_hbfs.py"), str(output), "--strict"], check=True)
    with output.open("rb") as f:
        return base.digest(f, 0, HBFS_BYTES)

def assemble_candidate(backup, boot, boot_sha, stage, output, validator, repo):
    """Require full backup verification, then merge the validated staged extents."""
    meta = json.loads(base.regular(stage/"stage.json").read_text())
    if meta["state"] != "OFFLINE_PAYLOADS_AND_HBFS_ONLY":
        raise ValueError("stage is not an offline candidate")
    cat = base.regular(stage/"payloads.img")
    hbfs = base.regular(stage/"hbfs.img")
    if cat.stat().st_size != meta["payloads_bytes"] or not 512 < cat.stat().st_size <= 65*1024**2:
        raise ValueError("catalog size mismatch")
    if hbfs.stat().st_size != HBFS_BYTES or meta["hbfs_bytes"] != HBFS_BYTES:
        raise ValueError("HBFS size mismatch")
    for path, expected in [(cat, meta["payloads_sha256"]), (hbfs, meta["hbfs_sha256"])]:
        with path.open("rb") as f:
            if base.digest(f, 0, path.stat().st_size) != expected:
                raise ValueError("staged image changed")
    enabled = meta.get("include_brassyn")
    if type(enabled) is not bool:
        raise ValueError("explicit stage profile required; regenerate old stages")
    if set(meta["pins"]) != set(NAMES if enabled else NAMES[:-1]):
        raise ValueError("stage profile/pin mismatch")
    for target in range(4):
        mode = target_mode(target, enabled)
        subprocess.run([str(base.regular(validator)), str(cat), mode, str(target)], check=True)
    subprocess.run([sys.executable, str(repo/"tools/fsck_hbfs.py"), str(hbfs), "--strict"], check=True)
    source, sectors, original = base.verified_backup(backup)
    entries = layout(original, sectors, cat.stat().st_size)
    report = base.assemble(source, boot, output, sectors, entries, boot_sha)
    with output.open("r+b") as out:
        for partition, path, expected in [(entries[3], cat, meta["payloads_sha256"]),
                                           (entries[4], hbfs, meta["hbfs_sha256"])]:
            offset = partition["start"]*512
            length = (partition["end"]-partition["start"]+1)*512
            if length != path.stat().st_size:
                raise ValueError("partition length mismatch")
            out.seek(offset)
            with path.open("rb") as src:
                while chunk := src.read(1024**2):
                    out.write(chunk)
            out.flush()
            if base.digest(out, offset, length) != expected:
                raise ValueError("partition readback mismatch")
            report["verified_extents"].append((offset, length, expected))
        import os
        out.flush()
        os.fsync(out.fileno())
        if base.read_gpt(out, sectors) != entries:
            raise ValueError("final GPT mismatch")
    report["state"] = "OFFLINE_MULTIBOOT_DATA_ONLY"
    report["include_brassyn"] = enabled
    report["blocked"] = meta["blocked"] + ["internal EFI boot"]
    if enabled:
        report["blocked"].append("Windows partition placement")
    with output.with_suffix(".json").open("x") as f:
        json.dump(report, f, indent=2)
    return report

def main():
    p = argparse.ArgumentParser(description=__doc__)
    if len(sys.argv)>1 and sys.argv[1]=="assemble":
        p.add_argument("backup", type=Path)
        p.add_argument("boot", type=Path)
        p.add_argument("stage", type=Path)
        p.add_argument("output", type=Path)
        p.add_argument("--boot-sha256", required=True)
        p.add_argument("--validator", type=Path, required=True)
        p.add_argument("--mellivora", type=Path, required=True)
        a=p.parse_args(sys.argv[2:])
        print(json.dumps(assemble_candidate(a.backup,a.boot,a.boot_sha256,a.stage,
                         a.output,a.validator,a.mellivora),indent=2))
        return
    for name in NAMES[:-1]:
        p.add_argument("--"+name, type=Path, required=True)
    p.add_argument("--include-brassyn", action="store_true", help="private opt-in; requires user-supplied licensed Windows 2000 and NTATV")
    p.add_argument("--ntatv", type=Path, help="user-supplied NTATV loader, not Windows installation media")
    p.add_argument("--pins", type=Path, required=True)
    p.add_argument("--mellivora", type=Path, required=True)
    p.add_argument("--validator", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    pins = json.loads(base.regular(args.pins).read_text())
    if args.include_brassyn != (args.ntatv is not None):
        p.error("--include-brassyn and --ntatv must be supplied together")
    raw = catalog(vars(args), pins, args.include_brassyn)
    args.output.mkdir(mode=0o700)
    cat = args.output/"payloads.img"
    with cat.open("xb") as f:
        f.write(raw)
    for target in range(4):
        mode = target_mode(target, args.include_brassyn)
        subprocess.run([str(base.regular(args.validator)), str(cat), mode, str(target)], check=True)
    hbfs = args.output/"hbfs.img"
    sha = build_hbfs(args.mellivora.resolve(), hbfs.resolve())
    report = dict(state="OFFLINE_PAYLOADS_AND_HBFS_ONLY",
                  payloads_sha256=hashlib.sha256(raw).hexdigest(),
                  payloads_bytes=len(raw), hbfs_sha256=sha, hbfs_bytes=HBFS_BYTES,
                  pins=pins, include_brassyn=args.include_brassyn,
                  blocked=["runtime partition mapping and ATA writes", "physical Mellivora launch alongside the existing Windows installation"])
    if args.include_brassyn:
        report["blocked"].append("NTATV Windows disk mapping and installed OS")
    (args.output/"stage.json").write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps(report, indent=2))
if __name__ == "__main__":
    main()
