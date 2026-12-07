#!/usr/bin/env python3
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
import json
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from configs import CONFIGS
from juliet import JULIET, cases, load_plan

ROOT = Path(__file__).resolve().parent.parent
BENCH = ROOT / "benchmarks"
BUILD = ROOT / "build" / "ll"
RAW = ROOT / "results" / "raw"
PLUGIN = ROOT / "analyzer" / "build" / "IntervalPass.so"
LLVM_LINK = shutil.which("llvm-link") or shutil.which("llvm-link-14") or "llvm-link"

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


def compile_juliet(case, directory, timeout):
    modules = []
    macro = "OMITGOOD" if case["variant"] == "bad" else "OMITBAD"
    for index, source in enumerate(case["sources"]):
        path = JULIET / "testcases" / source
        ir = Path(directory) / f"{index}.ll"
        compiler = "clang++" if path.suffix == ".cpp" else "clang"
        command = [compiler, *CLANG[1:], "-I", str(JULIET / "testcasesupport"),
                   f"-D{macro}", "-DINCLUDEMAIN", str(path), "-o", str(ir)]
        subprocess.run(command, capture_output=True, text=True, check=True, timeout=timeout)
        modules.append(ir)
    if len(modules) == 1:
        return modules[0]
    linked = Path(directory) / "linked.ll"
    subprocess.run([LLVM_LINK, "-S", *map(str, modules), "-o", str(linked)],
                   capture_output=True, text=True, check=True, timeout=timeout)
    return linked


def run_juliet_case(case, timeout):
    records = {name: {**case, "findings": [], "stats": [], "seconds": 0} for name in CONFIGS}
    # Compile once per variant, run every configuration, then release its IR.
    with tempfile.TemporaryDirectory(prefix="juliet-") as directory:
        try:
            ll = compile_juliet(case, directory, timeout)
        except (subprocess.SubprocessError, OSError) as error:
            for record in records.values():
                record.update(error_record(error, "compile"))
            return records
        for name, passes in CONFIGS.items():
            try:
                findings, stats, seconds = analyze(ll, passes, timeout)
                records[name].update(status="ok", findings=findings, stats=stats, seconds=seconds)
            except (subprocess.SubprocessError, OSError, ValueError, KeyError) as error:
                records[name].update(error_record(error, "analysis"))
    return records


def run_juliet(plan, timeout, workers=4):
    raw = RAW / "juliet"
    raw.mkdir(parents=True, exist_ok=True)
    (raw / "selection.json").write_text(json.dumps(plan, indent=2) + "\n")
    if not plan["available"]:
        print(f"Juliet skipped: {plan['reason']}")
        return

    jobs = list(cases(plan))
    print(f"Juliet: {len(plan['selected'])} manifest cases, {len(jobs)} good/bad variants, "
          f"{workers} workers", flush=True)
    counts = Counter()
    with ExitStack() as stack:
        outputs = {name: stack.enter_context((raw / f"{name}.jsonl").open("w")) for name in CONFIGS}
        with ThreadPoolExecutor(max_workers=workers) as pool:
            for index, records in enumerate(pool.map(lambda case: run_juliet_case(case, timeout), jobs), 1):
                for name, record in records.items():
                    outputs[name].write(json.dumps(record) + "\n")
                    counts[name, record["status"]] += 1
                if index % 200 == 0 or index == len(jobs):
                    print(f"  Juliet: {index}/{len(jobs)} variants processed", flush=True)
    for name in CONFIGS:
        completed = counts[name, "ok"]
        print(f"  juliet/{name}: {completed} completed, {len(jobs) - completed} failed")


def main():
    parser = argparse.ArgumentParser(description="Run local and/or Juliet benchmarks.")
    parser.add_argument("--suite", choices=("all", "local", "juliet"), default="all")
    parser.add_argument("--timeout", type=float, default=30, help="per-process time limit in seconds")
    parser.add_argument("--jobs", type=int, default=4, help="concurrent Juliet variants (default: 4)")
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    if args.jobs <= 0:
        parser.error("--jobs must be positive")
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
        run_juliet(plan, args.timeout, args.jobs)


if __name__ == "__main__":
    main()
