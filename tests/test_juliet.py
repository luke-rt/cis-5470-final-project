"""Regression checks for independent labels, case scoring, and process failures."""

import contextlib
import io
import json
import subprocess
import sys
import tempfile
import unittest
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

    def test_manifest_labels_are_independent_of_comments_and_good_variants(self):
        plan, records = self.records()
        self.assertEqual(plan["selected"][0]["flaw_lines"], [3])
        self.assertEqual(records[0]["expected"], [3])
        self.assertEqual(records[1]["expected"], [])

    def test_unsupported_sources_are_excluded_before_analysis(self):
        for name in ("CWE190_Integer_Overflow__unsigned_int_max_add_01.c",
                     "CWE190_Integer_Overflow__int_max_add_51a.c"):
            (self.source.parent / name).write_text("int value;\n")
        plan = juliet.load_plan(self.root)
        self.assertEqual(len(plan["selected"]), 1)
        self.assertEqual(len(plan["excluded"]), 2)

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
