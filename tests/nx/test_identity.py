"""Synthetic sanity and packaging verification of the private disc banner."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tools"))
from nx.identity import decode_rgb5a3,jpeg_size

class BannerIdentityTests(unittest.TestCase):
    def test_tiled_rgb555_and_rgb4a3(self):
        raw=bytearray(0x1960)
        raw[:4]=b"BNR1"
        struct.pack_into(">H",raw,0x20,0xFC00)  # opaque red
        struct.pack_into(">H",raw,0x22,0x83E0)  # opaque green
        struct.pack_into(">H",raw,0x28,0x801F)  # next row in tile
        struct.pack_into(">H",raw,0x40,0x3F00)  # second tile, alpha 3/7, red
        out=decode_rgb5a3(raw)
        self.assertEqual(len(out),96*32*3)
        self.assertEqual(out[:6],bytes((255,0,0,0,255,0)))
        self.assertEqual(out[288:291],bytes((0,0,255)))
        self.assertEqual(out[12:15],bytes((109,0,0)))

    def test_jpeg_checked_dimensions_and_truncation(self):
        fake=b"\xff\xd8\xff\xc0\x00\x08\x08\x01\x00\x01\x00\x00\xff\xd9"
        self.assertEqual(jpeg_size(fake),(256,256))
        with self.assertRaises(ValueError):
            jpeg_size(fake[:-1])

if __name__=="__main__":
    unittest.main()
