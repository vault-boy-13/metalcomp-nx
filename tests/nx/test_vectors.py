"""Synthetic tests of the independent T02/T03 protocol, never assuming a CPU backend."""
from __future__ import annotations

from copy import deepcopy
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"tools"))
from nx import vectors as v
from nx.census import mark, symbol_ranges
from collections import Counter


class VectorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.suite = v.load_suite()
        cls.by_id = {c["id"]:c for c in cls.suite["cases"]}

    def test_all_sourced_goldens_against_independent_math(self):
        for c in self.suite["cases"]:
            if c["expected"] is not None:
                with self.subTest(id=c["id"]):
                    actual = v.oracle(c)
                    self.assertIsNotNone(actual)
                    self.assertIsNone(v.first_difference(c["expected"], actual))

    def test_coverage_and_no_fake_execution_pass(self):
        r=v.report(self.suite)
        self.assertEqual({"memory","integer","shift-rotate","cr-xer","control-flow","fp","paired","psq-gqr","system"},
                         {c["group"] for c in r["cases"]})
        for row in r["cases"]:
            for phase in ("host_o0","host_o2","aarch64_compile","aarch64_execute"):
                self.assertIn(row["runs"][phase]["status"], ("NOT TESTED","BLOCKED"))
        self.assertGreater(r["summary"]["independent_math"]["PASS"],0)
        self.assertGreater(r["summary"]["independent_math"]["BLOCKED"],0)

    def mutated(self, id, mutate, delta):
        case=self.by_id[id]
        observation=deepcopy(v.oracle(case))
        mutate(observation)
        result=v.compare(case,observation)
        self.assertEqual(result["status"],"FAIL")
        self.assertEqual(result["firstDiff"]["field"],delta)

    def test_mmio64_swap_is_detected(self):
        self.mutated("M-MMIO64-READ",lambda o:o["io"].reverse(),"$.io[0].ea")

    def test_mmio64_double_issue_is_detected(self):
        self.mutated("M-MMIO64-WRITE",lambda o:o["io"].append(o["io"][-1]),"$.io.length")

    def test_wrong_carry_is_detected(self):
        self.mutated("I-ADDE-CARRY",lambda o:o["state"].__setitem__("xer","00000000"),"$.state.xer")

    def test_single_bit_is_detected(self):
        self.mutated("P-MERGE01",lambda o:o["state"].__setitem__("f1.1","4010000000000001"),"$.state.f1.1")

    def test_first_error_and_no_writes_required_on_unknown_target(self):
        c=self.by_id["B-UNKNOWN-ENTRY"]
        self.assertEqual(v.oracle(c)["error"],"UNMAPPED_ENTRY")
        self.mutated("B-UNKNOWN-ENTRY",
                     lambda o:o["writes"].append({"ea":"00000100","bytes":"01"}),"$.writes.length")
        self.mutated("B-UNKNOWN-ENTRY",lambda o:o.__setitem__("error","UNALIGNED_TARGET"),"$.error")

    def test_failed_boundary_no_partial_write(self):
        for name in ("M-RAM-TO-MMIO","M-MEM1-PAST","M-EA32-WRAP"):
            c=self.by_id[name]
            self.assertTrue(v.oracle(c)["error"])
            self.assertEqual(v.oracle(c)["writes"],[])

    def test_missing_or_unexpected_state_is_not_a_pass(self):
        self.mutated("F-SIGNED-ZERO",lambda o:o["state"].pop("fpscr"),"$.state.fpscr")
        self.mutated("B-UNKNOWN-ENTRY",lambda o:o["state"].__setitem__("extra","00000000"),"$.state.extra")

    def test_cannot_borrow_math_pass_as_compile_or_arm_execution(self):
        with self.assertRaises(ValueError):
            v.report(self.suite,{"phase":"aarch64_compile","suiteSha256":v.file_sha256(v.SUITE),
                                 "artifactSha256":"0"*64,"adapter":"not a runtime","observations":{}})

    def test_probe_mask_encoding_does_not_change_operands(self):
        # PPC XFX-form bits: known mtcrf 0x81,r4 and mfcr r3.
        from nx.reference_probe import ENC
        self.assertEqual(ENC["I-MTCRF"],(0x7c881120,0x7c600026))

    def test_unit_of_coverage_is_static_word_not_dynamic_reach(self):
        raw=Counter()
        mark((31<<26)|(20<<1),raw)
        mark((31<<26)|(150<<1)|1,raw)
        mark((19<<26)|(528<<1)|1,raw)
        self.assertEqual(raw,{"lwarx":1,"stwcx.":1,"bcctr*":1,"link-bit-branch":1})
        r,bad=symbol_ranges("a = .text:0x80000000; // type:function size:0x8\n"
                            "b = .text:0x80000004; // type:function size:0x8\n"
                            "c = .text:0x8000000c; // type:function size:0x10\n",
                            [{"address":0x80000000,"bytes":0x10}])
        self.assertEqual(r,[(0x80000000,0x8000000c)])
        self.assertEqual(bad,1)


if __name__ == "__main__":
    unittest.main()
