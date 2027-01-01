# SPDX-License-Identifier: GPL-3.0-only
import tempfile
import unittest
from pathlib import Path
from ntatv_mouse_trajectory import cursor, WIDTH, HEIGHT, STRIDE


class CursorMeasurementTests(unittest.TestCase):
    def test_pointer_at_known_position(self):
        data = bytearray(b"\x80\x50\x20\x00" * WIDTH * HEIGHT)
        for y in range(350, 364):
            for x in range(644, 650):
                p = y * STRIDE + x * 4
                data[p:p + 3] = b"\xff\xff\xff"
        with tempfile.TemporaryDirectory() as d:
            frame = Path(d) / "frame.raw"
            frame.write_bytes(data)
            self.assertEqual(cursor(frame), (644, 350))

    def test_rejects_non_plain_desktop(self):
        data = bytearray(b"\x80\x50\x20\x00" * WIDTH * HEIGHT)
        for x, y in ((644, 350), (750, 450)):
            p = y * STRIDE + x * 4
            data[p:p + 3] = b"\xff\xff\xff"
        with tempfile.TemporaryDirectory() as d:
            frame = Path(d) / "frame.raw"
            frame.write_bytes(data)
            with self.assertRaises(ValueError):
                cursor(frame)

    def test_rejects_truncated_frame(self):
        with tempfile.TemporaryDirectory() as d:
            frame = Path(d) / "frame.raw"
            frame.write_bytes(b"")
            with self.assertRaises(ValueError):
                cursor(frame)


if __name__ == "__main__":
    unittest.main()
