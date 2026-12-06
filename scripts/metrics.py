#!/usr/bin/env python3
import argparse
import csv
import json
import re
from collections import Counter
from pathlib import Path

from configs import CONFIGS
from juliet import CATEGORIES, cases, target_findings

ROOT = Path(__file__).resolve().parent.parent
BENCH = ROOT / "benchmarks"
RAW = ROOT / "results" / "raw"
OUT_MD = ROOT / "results" / "metrics.md"
OUT_CSV = ROOT / "results" / "metrics.csv"

KINDS = ["INT_OVERFLOW", "OOB"]

def ground_truth():
    truth = set()
    for src in sorted(BENCH.glob("*/*.c")):
        for lineno, text in enumerate(src.read_text().splitlines(), 1):
            m = re.search(r"//\s*EXPECT:\s*(\w+)", text)
            if m:
                truth.add((f"{src.parent.name}/{src.stem}", lineno, m.group(1)))
    return truth


def report_local():
    truth = ground_truth()
    rows, mismatches = [], []
    for cfg in CONFIGS:
        recs = [json.loads(l) for l in (RAW / f"{cfg}.jsonl").read_text().splitlines()]
        found = {(r["bench"], f["line"], f["kind"]) for r in recs for f in r["findings"]}
        ms = sum(s["time_us"] for r in recs for s in r["stats"]) / 1000
        for kind in KINDS:
            t = {x for x in truth if x[2] == kind}
            p = {x for x in found if x[2] == kind}
            tp, fp, fn = len(t & p), len(p - t), len(t - p)
            rows.append({"config": cfg, "kind": kind, "tp": tp, "fp": fp, "fn": fn,
                         "precision": round(tp / (tp + fp), 2) if tp + fp else None,
                         "recall": round(tp / (tp + fn), 2) if tp + fn else None,
                         "analysis_ms": round(ms, 2)})
            if cfg == "full":
                mismatches += [f"- false positive {kind}: `{b}.c:{l}`" for b, l, _ in sorted(p - t)]
                mismatches += [f"- missed {kind}: `{b}.c:{l}`" for b, l, _ in sorted(t - p)]

    lines = ["# Current results", "",
             "| config | bug kind | TP | FP | FN | precision | recall | analysis time (ms) |",
             "|---|---|---:|---:|---:|---:|---:|---:|"]
    for r in rows:
        lines.append(f"| {r['config']} | {r['kind']} | {r['tp']} | {r['fp']} | {r['fn']} | "
                     f"{r['precision']} | {r['recall']} | {r['analysis_ms']} |")
    lines += ["", "Current mismatches (full):", *(mismatches or ["- none"]), ""]

    OUT_MD.write_text("\n".join(lines))
    with OUT_CSV.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(rows)
    print("\n".join(lines))


JULIET_FIELDS = ["config", "cwe", "kind", "cases", "failed", "tp", "fp", "fn", "tn",
                 "precision", "recall", "analysis_ms", "other_warnings"]


def score_juliet(plan, records, config):
    expected = {case["case"]: case for case in cases(plan)}
    ids = [record["case"] for record in records]
    if len(ids) != len(set(ids)) or set(ids) != set(expected):
        raise ValueError(f"{config}: missing, duplicate, or unexpected Juliet cases; rerun benchmarks")
    for record in records:
        if any(record.get(key) != value for key, value in expected[record["case"]].items()):
            raise ValueError(f"{config}: case metadata disagrees with selection.json: {record['case']}")
        if record["status"] not in {"ok", "compile_error", "compile_timeout",
                                    "analysis_error", "analysis_timeout"}:
            raise ValueError(f"{config}: invalid case status: {record['case']}")

    rows, mismatches = [], []
    for cwe, kind in CATEGORIES.values():
        group = [record for record in records if record["cwe"] == cwe]
        counts = Counter()
        micros, other = 0, 0
        for record in group:
            if record["status"] != "ok":
                counts["failed"] += 1
                if config == "full":
                    mismatches.append(f"- {record['status']}: `{record['case']}`")
                continue
            target = target_findings(record)
            buggy, flagged = bool(record["expected"]), bool(target)
            outcome = ("tp" if flagged else "fn") if buggy else ("fp" if flagged else "tn")
            counts[outcome] += 1
            micros += sum(stat["time_us"] for stat in record["stats"])
            other += len(record["findings"]) - len(target)
            if config == "full" and outcome in {"fp", "fn"}:
                detail = f"manifest lines {record['expected']}" if buggy else "expected no target warning"
                mismatches.append(f"- {'missed' if buggy else 'false positive'} {kind}: "
                                  f"`{record['case']}` ({detail})")
        tp, fp, fn = counts["tp"], counts["fp"], counts["fn"]
        rows.append({"config": config, "cwe": cwe, "kind": kind, "cases": len(group),
                     "failed": counts["failed"], "tp": tp, "fp": fp, "fn": fn, "tn": counts["tn"],
                     "precision": round(tp / (tp + fp), 2) if tp + fp else None,
                     "recall": round(tp / (tp + fn), 2) if tp + fn else None,
                     "analysis_ms": round(micros / 1000, 2), "other_warnings": other})
    return rows, mismatches


def report_juliet():
    raw = RAW / "juliet"
    plan = json.loads((raw / "selection.json").read_text())
    rows, mismatches = [], []
    lines = ["# Juliet results", ""]
    if not plan["available"]:
        lines += [f"Skipped: {plan['reason']}", ""]
    else:
        for config in CONFIGS:
            records = [json.loads(line) for line in (raw / f"{config}.jsonl").read_text().splitlines()]
            group, errors = score_juliet(plan, records, config)
            rows.extend(group)
            mismatches.extend(errors)
        lines += [f"Selection policy: `{plan['policy']}`. "
                  f"{len(plan['selected'])} C sources, each compiled as a good and a bad case.", "",
                  "Scores count cases, not individual warning locations. A target-category warning "
                  "in the test source flags that case. Good cases expect no target warnings; bad "
                  "cases expect a target warning. Manifest locations are retained as evidence, "
                  "but may identify an earlier buffer choice rather than the eventual access.", "",
                  "Failed compilations/analyses are counted separately and excluded from accuracy "
                  "metrics. Other-category and support/header warnings remain in raw output and "
                  "are counted in the CSV's other_warnings column.", "",
                  "| config | CWE | kind | cases | failed | TP | FP | FN | TN | precision | recall | analysis time (ms) |",
                  "|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
        for row in rows:
            values = [row[field] for field in JULIET_FIELDS if field != "other_warnings"]
            lines.append("| " + " | ".join("n/a" if value is None else str(value) for value in values) + " |")
        lines += ["", "Excluded source files (selection is independent of analyzer output):", ""]
        for reason, count in sorted(Counter(item["reason"] for item in plan["excluded"]).items()):
            lines.append(f"- {count}: {reason}")
        lines += [f"- {plan['excluded_cpp_files']}: C++ files", "",
                  "The detailed selection, source hashes, and manifest hash are in "
                  "`results/raw/juliet/selection.json`.", "",
                  "Current mismatches and failures (full):", *(mismatches or ["- none"]), ""]
    (ROOT / "results" / "juliet-metrics.md").write_text("\n".join(lines))
    with (ROOT / "results" / "juliet-metrics.csv").open("w", newline="") as output:
        writer = csv.DictWriter(output, fieldnames=JULIET_FIELDS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    print("\n".join(lines))


def main():
    parser = argparse.ArgumentParser(description="Score local and/or Juliet analyzer results.")
    parser.add_argument("--suite", choices=("all", "local", "juliet"), default="all")
    args = parser.parse_args()
    if args.suite != "juliet":
        report_local()
    if args.suite != "local":
        if not (RAW / "juliet" / "selection.json").exists():
            if args.suite == "juliet":
                parser.error("missing Juliet results; run make bench SUITE=juliet first")
            print("Juliet results not present; run make bench to include Juliet.")
        else:
            try:
                report_juliet()
            except (ValueError, OSError) as error:
                parser.error(str(error))


if __name__ == "__main__":
    main()
