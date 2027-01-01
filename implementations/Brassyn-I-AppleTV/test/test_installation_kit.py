# SPDX-License-Identifier: GPL-3.0-only
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import installation_kit as kit
import install_image as disk


class InstallationKitTests(unittest.TestCase):
    def test_backup_and_extraction(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            image = root / "factory.raw"
            sectors = 100
            recovery = dict(type=str(disk.RECOVERY), id=str(uuid.uuid4()),
                            start=40, end=49, flags=0, name="Recovery")
            table = disk.table_for([recovery])
            identity = uuid.uuid4()
            with image.open("xb") as f:
                f.truncate(sectors * 512)
                f.seek(510)
                f.write(b"\x55\xaa")
                f.write(disk.make_header(1, sectors-1, 2, sectors, identity, table))
                f.write(table)
                f.seek(40 * 512)
                f.write(b"R" * 5120)
                f.seek((sectors-33) * 512)
                f.write(table)
                f.write(disk.make_header(sectors-1, 1, sectors-33, sectors, identity, table))
            original = image.read_bytes()
            sha = hashlib.sha256(original).hexdigest()
            with self.assertRaises(ValueError):
                kit.backup_manifest(image, len(original), "0" * 64)
            self.assertFalse((root / "VERIFIED.json").exists())
            with self.assertRaises(ValueError):
                kit.backup_manifest(image, len(original) + 512, sha)
            meta = kit.backup_manifest(image, len(original), sha)
            self.assertEqual(meta["sha256"], sha)
            self.assertEqual(disk.verified_backup(root)[2], [recovery])
            with self.assertRaises(ValueError):
                kit.backup_manifest(image, len(original), sha)
            extracted = root / "recovery.raw"
            result = kit.extract_partition(root, "Recovery", extracted)
            self.assertEqual(result["bytes"], 5120)
            self.assertEqual(extracted.read_bytes(), b"R" * 5120)
            self.assertEqual(image.read_bytes(), original)
            with self.assertRaises(ValueError):
                kit.extract_partition(root, "Recovery", extracted)

    def test_rescue_media(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            volume = root / "recovery.raw"
            with volume.open("xb") as f:
                f.truncate(64 * 1024**2)
                f.seek(1024)
                f.write(b"H+")
            sha = kit.file_sha(volume)
            dest = root / "rescue.img"
            with self.assertRaises(ValueError):
                kit.build_rescue(volume, dest, "0" * 64, 134000)
            self.assertFalse(dest.exists())
            meta = kit.build_rescue(volume, dest, sha, 134000)
            self.assertEqual(meta["state"], "RECOVERY_IMAGE_VERIFIED_NOT_BOOT_QUALIFIED")
            self.assertEqual(json.loads(dest.with_suffix(".media.json").read_text()), meta)
            self.assertEqual(kit.verify_image(dest, meta["sha256"], meta["bytes"])["state"],
                             "BYTES_VERIFIED_NOT_BOOT_QUALIFIED")
            with self.assertRaises(ValueError):
                kit.verify_image(dest, "0" * 64, meta["bytes"])
            with self.assertRaises(ValueError):
                kit.build_rescue(volume, dest, sha, 134000)
            self.assertEqual(kit.file_sha(volume), sha)


if __name__ == "__main__":
    unittest.main()
