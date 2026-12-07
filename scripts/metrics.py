#!/usr/bin/env python3
import argparse
import csv
import json
import re
from collections import Counter
from pathlib import Path

from configs import CONFIGS
from juliet import CATEGORIES, POLICY, cases, supported, target_findings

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


JULIET_FIELDS = ["config", "scope", "cwe", "kind", "cases", "failed", "tp", "fp", "fn", "tn",
                 "precision", "recall", "analysis_ms", "other_warnings"]
# "supported" restricts scoring to the families juliet.SUPPORTED names; "all" is every case.
SCOPES = ("supported", "all")


def score_juliet(plan, records, config):
    expected = {case["case"]: case for case in cases(plan)}
    seen, mismatches = set(), []
    counts = {(scope, cwe): Counter() for scope in SCOPES for cwe, _ in CATEGORIES.values()}
    for record in records:
        case_id = record["case"]
        if case_id in seen or case_id not in expected:
            raise ValueError(f"{config}: duplicate or unexpected Juliet cases; rerun benchmarks")
        seen.add(case_id)
        if any(record.get(key) != value for key, value in expected[record["case"]].items()):
            raise ValueError(f"{config}: case metadata disagrees with selection.json: {record['case']}")
        if record["status"] not in {"ok", "compile_error", "compile_timeout",
                                    "analysis_error", "analysis_timeout"}:
            raise ValueError(f"{config}: invalid case status: {record['case']}")

        in_scope = supported(record)
        groups = [counts[scope, record["cwe"]] for scope in SCOPES if scope == "all" or in_scope]

        def add(field, amount=1):
            for group in groups:
                group[field] += amount

        add("cases")
        if record["status"] != "ok":
            add("failed")
            if config == "full" and in_scope:
                mismatches.append(f"- {record['status']}: `{record['case']}`")
            continue
        target = target_findings(record)
        buggy, flagged = bool(record["expected"]), bool(target)
        outcome = ("tp" if flagged else "fn") if buggy else ("fp" if flagged else "tn")
        add(outcome)
        add("time_us", sum(stat["time_us"] for stat in record["stats"]))
        add("other", len(record["findings"]) - len(target))
        if config == "full" and in_scope and outcome in {"fp", "fn"}:
            detail = f"manifest locations {record['expected']}" if buggy else "expected no target warning"
            mismatches.append(f"- {'missed' if buggy else 'false positive'} {record['kind']}: "
                              f"`{record['case']}` ({detail})")
    if seen != set(expected):
        raise ValueError(f"{config}: missing Juliet cases; rerun benchmarks")

    rows = []
    for scope, cwe in counts:
        group = counts[scope, cwe]
        kind = next(k for c, k in CATEGORIES.values() if c == cwe)
        tp, fp, fn = group["tp"], group["fp"], group["fn"]
        rows.append({"config": config, "scope": scope, "cwe": cwe, "kind": kind,
                     "cases": group["cases"],
                     "failed": group["failed"], "tp": tp, "fp": fp, "fn": fn, "tn": group["tn"],
                     "precision": round(tp / (tp + fp), 2) if tp + fp else None,
                     "recall": round(tp / (tp + fn), 2) if tp + fn else None,
                     "analysis_ms": round(group["time_us"] / 1000, 2), "other_warnings": group["other"]})
    return rows, mismatches


def report_juliet():
    raw = RAW / "juliet"
    plan = json.loads((raw / "selection.json").read_text())
    rows, mismatches = [], []
    lines = ["# Juliet results", ""]
    if not plan["available"]:
        lines += [f"Skipped: {plan['reason']}", ""]
    else:
        if plan.get("policy") != POLICY:
            raise ValueError("Juliet results use an older selection policy; rerun make bench SUITE=juliet")
        for config in CONFIGS:
            with (raw / f"{config}.jsonl").open() as records:
                group, errors = score_juliet(plan, (json.loads(line) for line in records), config)
            rows.extend(group)
            mismatches.extend(errors)
        lines += [f"Selection policy: `{plan['policy']}`. "
                  f"{len(plan['selected'])} manifest cases, each compiled as a good and a bad variant. "
                  "All available C/C++ cases in CWE-190, CWE-121, and CWE-122 are included, "
                  "with no feature exclusions.", "",
                  "Scores count cases, not individual warning locations. A target-category warning "
                  "in any of the case's files flags that case. Good cases expect no target warnings; bad "
                  "cases expect a target warning. Manifest locations are retained as evidence, "
                  "but may identify an earlier buffer choice rather than the eventual access. "
                  "The table counts good and bad variants separately.", "",
                  "Failed compilations/analyses are counted separately and excluded from accuracy "
                  "metrics. Other-category and shared-support warnings remain in raw output and "
                  "are counted in the CSV's other_warnings column.", ""]
        in_scope = Counter(test["cwe"] for test in plan["selected"] if supported(test))
        titles = {
            "supported": "## Supported families\n\n"
                         "Only test families whose bug pattern the analyzer is built to check "
                         "(`SUPPORTED` in `scripts/juliet.py`, chosen by family name, not by results): "
                         "signed `int`/`int64_t` arithmetic for CWE-190; explicit index and copy-loop "
                         "accesses into fixed stack arrays or constant-size `malloc` buffers for "
                         "CWE-121/122. All flow variants, input sources, and languages of those families "
                         "are kept. Manifest cases in scope: "
                         + ", ".join(f"{in_scope[cwe]} CWE-{cwe}" for cwe, _ in CATEGORIES.values()) + ".",
            "all": "## All cases\n\n"
                   "Every available case, including library-call sinks (`memcpy`, `strcpy`, ...), "
                   "`alloca`/`new[]` storage, and unsigned or narrow integer types, which the analyzer "
                   "does not model and which count as misses.",
        }
        for scope in SCOPES:
            lines += [titles[scope], "",
                      "| config | CWE | kind | cases | failed | TP | FP | FN | TN | precision | recall | analysis time (ms) |",
                      "|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
            for row in rows:
                if row["scope"] == scope:
                    values = [row[field] for field in JULIET_FIELDS if field not in {"scope", "other_warnings"}]
                    lines.append("| " + " | ".join("n/a" if value is None else str(value) for value in values) + " |")
            lines.append("")
        lines += ["The manifest groups, source/header hashes, and manifest hash are in "
                  "`results/raw/juliet/selection.json`.", "",
                  f"Manifest entries with all files absent from the installed suite: {len(plan['missing_cases'])}. "
                  "These unavailable cases are listed in selection.json and are not scored.", "",
                  f"Current mismatches and failures (full, supported families): {len(mismatches)}. "
                  "First 100 shown; every case is recorded in `results/raw/juliet/full.jsonl`.",
                  *(mismatches[:100] or ["- none"]), ""]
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
