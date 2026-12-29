"""Synthetic tests for the pinned GameCube host path, with no game bytes or network."""
from __future__ import annotations

import hashlib
from io import BytesIO
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from gc_input.identify import InputError, dol_layout, inspect
from host_qa import input_script
from host_sources import normal_path, read_lock, validate_entry, verify_blob


def fixture():
    image = bytearray(0x2900)
    dol = bytearray(0x108)
    image[:8] = b"GM5E7D\0\0"
    image[0x1C:0x20] = b"\xc2\x33\x9f\x3d"
    struct.pack_into(">4I", image, 0x420, 0x2440, 0x2800, 12, 12)
    struct.pack_into(">I", dol, 0x00, 0x100)
    struct.pack_into(">I", dol, 0x48, 0x80004000)
    struct.pack_into(">I", dol, 0x90, 8)
    struct.pack_into(">III", dol, 0xD8, 0x80005000, 0x20, 0x80004000)
    dol[-8:] = b"\x60\x00\x00\x00\x4e\x80\x00\x20"  # nop; blr
    image[0x2440:0x2440 + len(dol)] = dol
    pin = dict(gameId="GM5E7D", discNumber=0, revision=0, bytes=len(image), dolOffset=0x2440,
               dolBytes=len(dol), entry=0x80004000, dolSha1=hashlib.sha1(dol).hexdigest(),
               dolSha256=hashlib.sha256(dol).hexdigest(), sha256=hashlib.sha256(image).hexdigest())
    return image, pin, dol


class DiscTest(unittest.TestCase):
    def insist_bad(self, mutator, text, size=None):
        image, pin, dol = fixture()
        mutator(image)
        with self.assertRaisesRegex(InputError, text):
            inspect(BytesIO(image), len(image) if size is None else size, pin)

    def test_exact_input(self):
        image, pin, dol = fixture()
        actual, output = inspect(BytesIO(image), len(image), pin)
        self.assertEqual(bytes(dol), output)
        self.assertEqual(pin["sha256"], actual["sha256"])
        self.assertEqual(pin["dolBytes"], actual["dol"]["bytes"])
        self.assertEqual(0x80004000, actual["dol"]["entry"])

    def test_wrong_region(self):
        self.insist_bad(lambda b: b.__setitem__(3, ord("P")), "Unsupported game ID")

    def test_wrong_revision(self):
        self.insist_bad(lambda b: b.__setitem__(7, 1), "Unsupported game ID")

    def test_unknown_magic(self):
        self.insist_bad(lambda b: b.__setitem__(0x1C, 0), "Expected uncompressed")

    def test_compressed_rejected(self):
        self.insist_bad(lambda b: b.__setitem__(slice(0, 4), b"CISO"), "Expected uncompressed")

    def test_truncated(self):
        self.insist_bad(lambda b: None, "outside the input", size=0x100)

    def test_wrong_dol_hash(self):
        self.insist_bad(lambda b: b.__setitem__(0x2545, 0), "DOL hash mismatch")

    def test_same_dol_wrong_full_disc(self):
        self.insist_bad(lambda b: b.__setitem__(0x2900 - 1, 0x88), "Full disc hash mismatch")

    def test_wrong_fst_range(self):
        self.insist_bad(lambda b: struct.pack_into(">I", b, 0x428, 0xFFFFFFFF), "Invalid FST")

    def test_fst_overlaps_dol(self):
        self.insist_bad(lambda b: struct.pack_into(">I", b, 0x424, 0x2500), "FST overlaps")

    def test_section_overflows_disc(self):
        self.insist_bad(lambda b: struct.pack_into(">I", b, 0x2440 + 0x90, 0xFFFFFFFC), "outside the disc")

    def test_section_overflows_mem1(self):
        self.insist_bad(lambda b: struct.pack_into(">I", b, 0x2440 + 0x48, 0x817FFFFC), "outside MEM1")

    def test_bad_entry(self):
        self.insist_bad(lambda b: struct.pack_into(">I", b, 0x2440 + 0xE0, 0x80005000),
                        "entry is not in executable text")

    def test_bss_cannot_overlap_text(self):
        _, _, dol = fixture()
        struct.pack_into(">II", dol, 0xD8, 0x80004000, 8)
        with self.assertRaisesRegex(InputError, "BSS overlaps text"):
            dol_layout(dol[:0x100], len(dol))

    def test_overlapping_files_or_virt(self):
        for offset, addr, message in ((0x100, 0x80005000, "file"), (0x108, 0x80004000, "MEM1")):
            with self.subTest(message=message):
                _, _, dol = fixture()
                for at, val in ((0x1C, offset), (0x64, addr), (0xAC, 8)):
                    struct.pack_into(">I", dol, at, val)
                with self.assertRaisesRegex(InputError, f"Overlapping DOL {message}"):
                    dol_layout(dol[:0x100], 0x110)


class SourceTests(unittest.TestCase):
    def test_lock_current_pins(self):
        lock = read_lock()
        paths = {validate_entry(row) for row in lock["files"]}
        self.assertEqual(30, len(paths))
        self.assertFalse(any("test_stubs" in p.name or p.suffix in (".dol", ".dsy", ".iso", ".png", ".ico") for p in paths))

    def test_ignore_unreviewed_paths_urls_and_revision(self):
        row = read_lock()["files"][0]
        for field, value in (("path", "../escaped"), ("url", "https://example.com/code"), ("revision", "main")):
            with self.subTest(field=field), self.assertRaises(ValueError):
                validate_entry(row | {field:value})
        for path in ("c:/escaped", "//elsewhere/share", "d/runtime/../../escaped"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                normal_path(path)

    def test_fail_closed_on_tamper(self):
        b = b"safe source\n"
        ok = dict(path="d/test", bytes=len(b), sha256=hashlib.sha256(b).hexdigest(),
                  gitBlob=hashlib.sha1(f"blob {len(b)}\0".encode()+b).hexdigest())
        verify_blob(ok, b)
        with self.assertRaisesRegex(ValueError, "Source mismatch"):
            verify_blob(ok, b"SAFE source\n")
        with self.assertRaisesRegex(ValueError, "Source mismatch"):
            verify_blob(ok | {"gitBlob":"0"*40}, b)


class QaTests(unittest.TestCase):
    def test_input_script_bounded(self):
        self.assertEqual(input_script("300:START,820:DOWN,2100-2160:SU"), "300:START,820:DOWN,2100-2160:SU")
        for value in ("0:UNDEFINED", "2-1:SU", "32000:B", "1:A,", "1:{}"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                input_script(value)


if __name__ == "__main__":
    unittest.main()
