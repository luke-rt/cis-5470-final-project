#!/usr/bin/env python3
import argparse
import json
import subprocess
import sys
import time
from pathlib import Path

from configs import CONFIGS
from juliet import JULIET, cases, load_plan

ROOT = Path(__file__).resolve().parent.parent
BENCH = ROOT / "benchmarks"
BUILD = ROOT / "build" / "ll"
RAW = ROOT / "results" / "raw"
PLUGIN = ROOT / "analyzer" / "build" / "IntervalPass.so"

CLANG = ["clang", "-emit-llvm", "-S", "-g", "-O0", "-Xclang", "-disable-O0-optnone",
         "-fno-discard-value-names", "-w"]


def compile_ir(src: Path) -> Path:
    out = BUILD / src.parent.name / (src.stem + ".ll")
    out.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run([*CLANG, str(src), "-o", str(out)], check=True)
    return out


def analyze(ll: Path, passes: str, timeout=30):
    cmd = ["opt", f"-load-pass-plugin={PLUGIN}", f"-passes={passes}", "-disable-output", str(ll)]
    t0 = time.perf_counter()
    proc = subprocess.run(cmd, capture_output=True, text=True, check=True, timeout=timeout)
    seconds = time.perf_counter() - t0
    records = [json.loads(l) for l in proc.stdout.splitlines() if l.startswith("{")]
    findings = [r for r in records if r["kind"] != "STATS"]
    stats = [r for r in records if r["kind"] == "STATS"]
    return findings, stats, seconds


def run_local(timeout):
    srcs = sorted(BENCH.glob("*/*.c"))
    print(f"Compiling {len(srcs)} benchmarks...")
    lls = {src: compile_ir(src) for src in srcs}

    RAW.mkdir(parents=True, exist_ok=True)
    for name, passes in CONFIGS.items():
        lines = []
        for src in srcs:
            findings, stats, seconds = analyze(lls[src], passes, timeout)
            lines.append(json.dumps({"bench": f"{src.parent.name}/{src.stem}",
                                     "seconds": seconds, "findings": findings,
                                     "stats": stats}))
        (RAW / f"{name}.jsonl").write_text("\n".join(lines) + "\n")
        print(f"  local/{name}: done")


def error_record(error, stage):
    timed_out = isinstance(error, subprocess.TimeoutExpired)
    detail = getattr(error, "stderr", None) or str(error)
    if isinstance(detail, bytes):
        detail = detail.decode(errors="replace")
    return {"status": f"{stage}_{'timeout' if timed_out else 'error'}", "error": detail[-8000:]}


def run_juliet(plan, timeout):
    raw = RAW / "juliet"
    raw.mkdir(parents=True, exist_ok=True)
    (raw / "selection.json").write_text(json.dumps(plan, indent=2) + "\n")
    if not plan["available"]:
        print(f"Juliet skipped: {plan['reason']}")
        return

    jobs = list(cases(plan))
    print(f"Compiling Juliet: {len(plan['selected'])} sources, {len(jobs)} good/bad cases...")
    compiled = {}
    for case in jobs:
        ll = BUILD / "juliet" / Path(case["source"]).with_suffix(f".{case['variant']}.ll")
        ll.parent.mkdir(parents=True, exist_ok=True)
        macro = "OMITGOOD" if case["variant"] == "bad" else "OMITBAD"
        command = [*CLANG, "-I", str(JULIET / "testcasesupport"), f"-D{macro}",
                   "-DINCLUDEMAIN", str(JULIET / "testcases" / case["source"]), "-o", str(ll)]
        try:
            subprocess.run(command, capture_output=True, text=True, check=True, timeout=timeout)
            compiled[case["case"]] = {"ll": ll}
        except (subprocess.SubprocessError, OSError) as error:
            compiled[case["case"]] = error_record(error, "compile")

    for name, passes in CONFIGS.items():
        records = []
        for case in jobs:
            record = {**case, "findings": [], "stats": [], "seconds": 0}
            result = compiled[case["case"]]
            if "ll" not in result:
                record.update(result)
            else:
                try:
                    findings, stats, seconds = analyze(result["ll"], passes, timeout)
                    record.update(status="ok", findings=findings, stats=stats, seconds=seconds)
                except (subprocess.SubprocessError, OSError, ValueError, KeyError) as error:
                    record.update(error_record(error, "analysis"))
            records.append(record)
        (raw / f"{name}.jsonl").write_text(
            "".join(json.dumps(record) + "\n" for record in records))
        failed = sum(record["status"] != "ok" for record in records)
        print(f"  juliet/{name}: {len(records) - failed} completed, {failed} failed")


def main():
    parser = argparse.ArgumentParser(description="Run local and/or Juliet benchmarks.")
    parser.add_argument("--suite", choices=("all", "local", "juliet"), default="all")
    parser.add_argument("--timeout", type=float, default=30, help="per-process time limit in seconds")
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    if not PLUGIN.exists():
        sys.exit(f"missing {PLUGIN}; run `make build` first")

    plan = None
    if args.suite != "local":
        if not JULIET.exists() and args.suite == "all":
            plan = {"available": False, "reason": "run python3 scripts/setup_juliet.py first"}
        else:
            try:
                plan = load_plan()
            except (ValueError, OSError) as error:
                parser.error(str(error))
    if args.suite != "juliet":
        run_local(args.timeout)
    if plan is not None:
        run_juliet(plan, args.timeout)


if __name__ == "__main__":
    main()
