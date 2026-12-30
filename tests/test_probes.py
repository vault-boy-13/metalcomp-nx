"""Synthetic fixtures only. No compiler, host artifacts or disc required."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from probe_loader import loader_span, scan
from probe_nx import dksh_info


class ProbeTests(unittest.TestCase):
    def test_fst_bounds(self):
        fst = struct.pack(">6I", 1 << 24, 0, 2, 0, 10, 4) + b"Loader.rel\0"
        self.assertEqual(loader_span(fst, 14), (10, 14))
        for buf, size in [(fst[:8], 14), (fst[:-1], 14), (fst, 13), (fst.upper(), 14)]:
            with self.assertRaises(ValueError):
                loader_span(buf, size)

    def test_hex_and_half_open_overlap(self):
        lines = [f"DVD: leu  {n:X} bytes do disco {a:X} para 80123456\r\n".encode()
                 for a, n in [(0, 16), (0, 17), (15, 20), (17, 0), (19, 1), (20, 1)]]
        report = scan(lines + [b"DVD: leu ?", b"DVD: falha lendo"], (16, 20), 128)
        self.assertEqual([report[k] for k in ("rows", "overlaps", "malformed", "failures")],
                         [6, 3, 1, 1])

    def test_dksh_envelope(self):
        data = bytearray(512)
        struct.pack_into("<4s5I", data, 0, b"DKSH", 24, 256, 256, 24, 1)
        struct.pack_into("<6I", data, 24, 1, 0, 12, 0, 0, 512)
        self.assertEqual(dksh_info(data, 1), dict(codeBytes=256, gprs=12, warpScratch=512))
        for buf, kind in [(data, 0), (data, 4), (data[:12], 1), (data[:-1], 1),
                          (b"BAD!" + data[4:], 1)]:
            with self.assertRaises(ValueError):
                dksh_info(buf, kind)
        struct.pack_into("<I", data, 28, 256)
        with self.assertRaises(ValueError):
            dksh_info(data, 1)
