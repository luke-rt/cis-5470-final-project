"""Regression checks for independent labels, case scoring, and process failures."""

import contextlib
import io
import json
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from copy import deepcopy
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import juliet
import metrics
import run_pipeline


class JulietTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for category in juliet.CATEGORIES:
            (self.root / "testcases" / category).mkdir(parents=True)
        support = self.root / "testcasesupport"
        support.mkdir()
        for name in ("std_testcase.h", "std_testcase_io.h"):
            (support / name).write_text("")
        self.name = "CWE190_Integer_Overflow__int_max_add_01.c"
        self.source = self.root / "testcases" / "CWE190_Integer_Overflow" / self.name
        self.source.write_text("/* POTENTIAL FLAW: a comment is not the label */\nint value;\nvalue++;\n")
        self.manifest = self.root / "manifest.xml"
        self.manifest.write_text(f'<container><testcase><file path="{self.name}">'
                                 '<flaw line="3" name="CWE-190: Integer Overflow"/>'
                                 '</file></testcase></container>')

    def records(self):
        plan = juliet.load_plan(self.root)
        records = [{**case, "status": "ok", "findings": [], "stats": [], "seconds": 0}
                   for case in juliet.cases(plan)]
        return plan, records

    def warning(self, line=3, file=None, kind="INT_OVERFLOW"):
        return {"kind": kind, "file": file or self.name, "line": line, "func": "test"}

    def add_case(self, names, flaw_file=None):
        manifest = ET.parse(self.manifest)
        case = ET.SubElement(manifest.getroot(), "testcase")
        for name in names:
            (self.source.parent / name).write_text("int value;\nvalue = 1;\nvalue++;\n")
            file = ET.SubElement(case, "file", path=name)
            if name == (flaw_file or names[0]):
                ET.SubElement(file, "flaw", line="3", name="CWE-190: Integer Overflow")
        manifest.write(self.manifest)

    def test_manifest_labels_are_independent_of_comments_and_good_variants(self):
        plan, records = self.records()
        labels = {f"CWE190_Integer_Overflow/{self.name}": [3]}
        self.assertEqual(plan["selected"][0]["flaw_lines"], labels)
        self.assertEqual(records[0]["expected"], labels)
        self.assertEqual(records[1]["expected"], {})

    def test_all_families_and_languages_are_included(self):
        for name in ("CWE190_Integer_Overflow__unsigned_int_max_add_01.c",
                     "CWE190_Integer_Overflow__int_max_add_02.c",
                     "CWE190_Integer_Overflow__alloca_loop_01.c",
                     "CWE190_Integer_Overflow__int_max_add_01.cpp"):
            self.add_case([name])
        plan = juliet.load_plan(self.root)
        self.assertEqual(len(plan["selected"]), 5)
        self.assertNotIn("excluded", plan)

    def test_multi_file_cases_keep_companion_labels_and_findings(self):
        main = "CWE190_Integer_Overflow__int_max_add_51a.c"
        sink = "CWE190_Integer_Overflow__int_max_add_51b.c"
        self.add_case([main, sink], flaw_file=sink)
        plan, records = self.records()
        test = plan["selected"][1]
        self.assertEqual(len(test["sources"]), 2)
        self.assertEqual(test["flaw_lines"], {f"CWE190_Integer_Overflow/{sink}": [3]})
        records[2]["findings"] = [self.warning(file=sink)]
        rows, _ = metrics.score_juliet(plan, iter(records), "full")
        row = next(row for row in rows if row["cwe"] == 190)
        self.assertEqual((row["tp"], row["fn"], row["tn"]), (1, 1, 2))

    def test_supported_scope_is_chosen_by_family_name(self):
        self.add_case(["CWE190_Integer_Overflow__unsigned_int_max_add_01.c"])
        plan, records = self.records()
        rows, _ = metrics.score_juliet(plan, iter(records), "full")
        cases = {row["scope"]: row["cases"] for row in rows if row["cwe"] == 190}
        self.assertEqual(cases, {"supported": 2, "all": 4})

        prefix = {121: "CWE121_Stack_Based_Buffer_Overflow__", 122: "CWE122_Heap_Based_Buffer_Overflow__"}
        for cwe, name, expected in [
                (121, "CWE805_int_declare_loop_54a.c", True),
                (121, "CWE805_int_alloca_loop_01.c", False),
                (121, "CWE131_loop_01.c", False),
                (121, "CWE805_char_declare_memcpy_01.c", False),
                (122, "CWE131_loop_83_goodG2B.cpp", True),
                (122, "c_CWE129_large_01.c", True),
                (122, "cpp_CWE129_large_01.cpp", False)]:
            test = {"cwe": cwe, "sources": [f"s01/{prefix[cwe]}{name}"]}
            self.assertEqual(juliet.supported(test), expected, name)

    def test_unlisted_sources_and_missing_companions_fail_instead_of_being_skipped(self):
        name = "CWE190_Integer_Overflow__extra_51b.c"
        self.add_case(["CWE190_Integer_Overflow__extra_51a.c", name], flaw_file=name)
        extra = self.source.parent / name
        extra.unlink()
        with self.assertRaisesRegex(ValueError, "missing or ambiguous"):
            juliet.load_plan(self.root)
        extra.write_text("int value;\nvalue = 1;\nvalue++;\n")
        (self.source.parent / "unlisted.cpp").write_text("int value;\n")
        with self.assertRaisesRegex(ValueError, "missing manifest cases"):
            juliet.load_plan(self.root)

    def test_entirely_absent_manifest_cases_are_listed(self):
        name = "CWE190_Integer_Overflow__missing_01.c"
        self.add_case([name])
        (self.source.parent / name).unlink()
        plan = juliet.load_plan(self.root)
        self.assertEqual(len(plan["selected"]), 1)
        self.assertEqual(plan["missing_cases"], [[name]])

    def test_cpp_groups_compile_sources_and_link_them_but_do_not_compile_headers(self):
        header, main, sink = "case.h", "case_a.cpp", "case_b.cpp"
        self.add_case([header, main, sink], flaw_file=sink)
        plan, records = self.records()
        case = records[2]
        self.assertEqual(len(plan["selected"][1]["sha256"]), 3)
        self.assertEqual(len(case["sources"]), 2)
        case["findings"] = [self.warning(file=header)]
        self.assertEqual(len(juliet.target_findings(case)), 1)
        with patch.object(run_pipeline.subprocess, "run") as run:
            run_pipeline.compile_juliet(case, self.root, 30)
        commands = [call.args[0] for call in run.call_args_list]
        self.assertEqual([cmd[0] for cmd in commands], ["clang++", "clang++", run_pipeline.LLVM_LINK])
        self.assertTrue(all("-DOMITGOOD" in cmd for cmd in commands[:2]))
        self.assertFalse(any(arg.endswith(".h") for cmd in commands for arg in cmd))

    def test_link_errors_are_reported_as_build_failures(self):
        self.add_case(["case_a.c", "case_b.c"], flaw_file="case_b.c")
        _, records = self.records()

        def compile(command, **kwargs):
            if command[0] == run_pipeline.LLVM_LINK:
                raise subprocess.CalledProcessError(1, command, stderr="link failed")

        with patch.multiple(run_pipeline, CONFIGS={"full": "interval<stats>"}), \
                patch.object(run_pipeline.subprocess, "run", side_effect=compile), \
                patch.object(run_pipeline, "analyze") as analyze:
            result = run_pipeline.run_juliet_case(records[2], 30)
        self.assertEqual(result["full"]["status"], "compile_error")
        analyze.assert_not_called()

    def test_missing_and_invalid_labels_fail_instead_of_becoming_safe_cases(self):
        for label in ("", '<flaw line="999" name="CWE-190: Integer Overflow"/>'):
            with self.subTest(label=label):
                self.manifest.write_text(f'<container><testcase><file path="{self.name}">'
                                         f'{label}</file></testcase></container>')
                with self.assertRaisesRegex(ValueError, "manifest flaw locations"):
                    juliet.load_plan(self.root)

    def test_case_scoring_accepts_warning_after_manifest_source_location(self):
        plan, records = self.records()
        records[0]["findings"] = [self.warning(line=20), self.warning(line=21)]
        rows, _ = metrics.score_juliet(plan, records, "full")
        row = next(row for row in rows if row["cwe"] == 190)
        self.assertEqual((row["tp"], row["tn"], row["fp"], row["fn"]), (1, 1, 0, 0))

    def test_wrong_category_and_support_warnings_do_not_satisfy_target(self):
        plan, records = self.records()
        records[0]["findings"] = [self.warning(file="io.c"), self.warning(kind="OOB")]
        records[1]["findings"] = [self.warning(file=f"/project/testcases/{self.name}")]
        rows, _ = metrics.score_juliet(plan, records, "full")
        row = next(row for row in rows if row["cwe"] == 190)
        self.assertEqual((row["tp"], row["tn"], row["fp"], row["fn"]), (0, 0, 1, 1))
        self.assertEqual(row["other_warnings"], 2)

    def test_process_failures_are_neither_misses_nor_correct_silence(self):
        plan, records = self.records()
        records[0]["status"] = "compile_error"
        records[1]["status"] = "analysis_timeout"
        rows, _ = metrics.score_juliet(plan, records, "full")
        row = next(row for row in rows if row["cwe"] == 190)
        self.assertEqual(row["failed"], 2)
        self.assertEqual(sum(row[key] for key in ("tp", "tn", "fp", "fn")), 0)
        self.assertIsNone(row["precision"])
        self.assertIsNone(row["recall"])

    def test_incomplete_duplicate_and_modified_results_are_rejected(self):
        plan, records = self.records()
        modified = deepcopy(records)
        modified[0]["expected"] = []
        stale = deepcopy(records)
        stale[0]["run_id"] = "previous-run"
        for bad in (records[:1], records + records[:1], modified, stale):
            with self.subTest(records=bad):
                with self.assertRaises(ValueError):
                    metrics.score_juliet(plan, bad, "full")

    def test_compile_timeout_is_recorded_and_other_variant_still_runs(self):
        plan = juliet.load_plan(self.root)

        def compile(command, **kwargs):
            if "-DOMITGOOD" in command:
                raise subprocess.TimeoutExpired(command, 0.01, stderr=b"timed out")

        with patch.multiple(run_pipeline, JULIET=self.root, BUILD=self.root / "build",
                            RAW=self.root / "raw", CONFIGS={"full": "interval<stats>"}), \
                patch.object(run_pipeline.subprocess, "run", side_effect=compile), \
                patch.object(run_pipeline, "analyze", return_value=([], [], 0.01)), \
                contextlib.redirect_stdout(io.StringIO()):
            run_pipeline.run_juliet(plan, 0.01)
        records = [json.loads(line) for line in
                   (self.root / "raw" / "juliet" / "full.jsonl").read_text().splitlines()]
        self.assertEqual([record["status"] for record in records], ["compile_timeout", "ok"])
        rows, _ = metrics.score_juliet(plan, records, "full")
        row = next(row for row in rows if row["cwe"] == 190)
        self.assertEqual((row["failed"], row["tn"], row["fn"]), (1, 1, 0))


if __name__ == "__main__":
    unittest.main()
