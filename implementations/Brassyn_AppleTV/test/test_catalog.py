# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import subprocess
import tempfile
import unittest
from catalog_fixture import image

ROOT=Path(__file__).resolve().parents[1]
class CatalogTests(unittest.TestCase):
    def test_catalog(self):
        macho=(ROOT/"build/mach_kernel").read_bytes()
        with tempfile.TemporaryDirectory() as work:
            path=Path(work)/"fixture.img"
            for mode in ("valid","bad","foreign","overlap","duplicate","bounds","payload-bad","macho-bad","guard-bad"):
                with self.subTest(mode=mode):
                    path.write_bytes(image(macho,mode))
                    subprocess.run([str(ROOT/"build/test_storage"),str(path),mode],check=True)
