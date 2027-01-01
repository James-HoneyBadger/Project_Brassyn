#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import struct
import unittest
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from qemu_fadt_timer import derive_fadt


class TestFadtTimer(unittest.TestCase):
    def fixture(self):
        b = bytearray(244)
        b[:4] = b"FACP"
        struct.pack_into("<I", b, 4, len(b))
        b[8] = 3
        struct.pack_into("<I", b, 76, 0x408)
        b[208:211] = bytes((1, 32, 0))
        struct.pack_into("<Q", b, 212, 0x408)
        b[9] = (-sum(b)) & 255
        return bytes(b)

    def test_only_expected_bytes_change(self):
        original = self.fixture()
        result = derive_fadt(original)
        self.assertEqual(sum(result) % 256, 0)
        self.assertEqual(struct.unpack_from("<I", result, 76)[0], 0x608)
        self.assertEqual(struct.unpack_from("<Q", result, 212)[0], 0x608)
        self.assertEqual(set(i for i,(x,y) in enumerate(zip(original,result)) if x != y), {9,77,213})

    def test_rejects_bad_or_already_modified_input(self):
        original = self.fixture()
        for bad in (original[:219], original[:-1]+b"x", derive_fadt(original)):
            with self.assertRaises(ValueError):
                derive_fadt(bad)


if __name__ == "__main__":
    unittest.main()
