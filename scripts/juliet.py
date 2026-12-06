"""Juliet selection and manifest labels, independent of analyzer results."""

import hashlib
import re
import xml.etree.ElementTree as ET
from uuid import uuid4
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
JULIET = ROOT / "external" / "juliet"
CATEGORIES = {
    "CWE190_Integer_Overflow": (190, "INT_OVERFLOW"),
    "CWE121_Stack_Based_Buffer_Overflow": (121, "OOB"),
    "CWE122_Heap_Based_Buffer_Overflow": (122, "OOB"),
}
POLICY = "baseline-c-v1"


def exclusion_reason(source, cwe):
    """Select baseline, single-file C arithmetic/index/loop tests by source alone."""
    if not source.name.endswith("_01.c"):
        return "non-baseline flow variant (including multi-file tests)"
    tail = source.name.split("__", 1)[-1]
    if cwe == 190:
        if not re.fullmatch(
            r"(?:int|int64_t)_(?:max|rand|fscanf|fgets)_"
            r"(?:add|multiply|square|postinc|preinc)_01\.c", tail
        ):
            return "outside signed int/int64_t arithmetic input families"
    else:
        if re.search(r"\b(?:ALLOCA|alloca)\s*\(", source.read_text()):
            return "alloca storage is not modeled"
        index = re.fullmatch(r"(?:c_)?CWE129_(?:large|rand|fgets|fscanf)_01\.c", tail)
        if not index and not tail.endswith("_loop_01.c"):
            return "outside direct-index/loop families (e.g. library-copy or socket tests)"
    return None


def load_plan(root=JULIET):
    """Fail on incomplete sources/labels rather than treating them as safe tests."""
    required = [root / "manifest.xml", root / "testcasesupport" / "std_testcase.h",
                root / "testcasesupport" / "std_testcase_io.h"]
    required += [root / "testcases" / name for name in CATEGORIES]
    missing = [str(path) for path in required if not path.exists()]
    if missing:
        raise ValueError("incomplete Juliet installation; run scripts/setup_juliet.py; "
                         "missing: " + ", ".join(missing))

    selected, excluded = [], []
    cpp_count = 0
    for category, (cwe, kind) in CATEGORIES.items():
        directory = root / "testcases" / category
        cpp_count += sum(1 for _ in directory.rglob("*.cpp"))
        for source in sorted(directory.rglob("*.c")):
            relative = source.relative_to(root / "testcases").as_posix()
            reason = exclusion_reason(source, cwe)
            if reason:
                excluded.append({"source": relative, "reason": reason})
            else:
                selected.append({"source": relative, "cwe": cwe, "kind": kind,
                                 "sha256": hashlib.sha256(source.read_bytes()).hexdigest()})
    if not selected:
        raise ValueError("Juliet selection is empty")

    by_name = {Path(item["source"]).name: item for item in selected}
    if len(by_name) != len(selected):
        raise ValueError("ambiguous Juliet source basenames")
    labels = {name: set() for name in by_name}
    for _, element in ET.iterparse(root / "manifest.xml", events=("end",)):
        if element.tag != "testcase":
            continue
        for file in element.findall("file"):
            name = Path(file.get("path", "").replace("\\", "/")).name
            if name not in by_name:
                continue
            for flaw in file.findall("flaw"):
                match = re.match(r"CWE-(\d+):", flaw.get("name", ""))
                if match and int(match[1]) == by_name[name]["cwe"]:
                    labels[name].add(int(flaw.get("line", "0")))
        element.clear()
    for item in selected:
        source = root / "testcases" / item["source"]
        lines = sorted(labels[source.name])
        if not lines or any(line < 1 or line > len(source.read_text().splitlines()) for line in lines):
            raise ValueError(f"missing or invalid manifest flaw locations for {item['source']}")
        item["flaw_lines"] = lines

    return {"available": True, "policy": POLICY, "run_id": uuid4().hex,
            "selected": selected, "excluded": excluded,
            "excluded_cpp_files": cpp_count,
            "manifest_sha256": hashlib.sha256((root / "manifest.xml").read_bytes()).hexdigest()}


def cases(plan):
    for source in plan["selected"]:
        for variant in ("bad", "good"):
            yield {"case": f"{source['source']}::{variant}", "source": source["source"],
                   "run_id": plan["run_id"], "source_sha256": source["sha256"],
                   "cwe": source["cwe"], "kind": source["kind"], "variant": variant,
                   "expected": source["flaw_lines"] if variant == "bad" else []}


def target_findings(record):
    """Score the target CWE in the test source; retain all other diagnostics in raw output."""
    return [finding for finding in record["findings"]
            if finding["kind"] == record["kind"]
            and Path(finding["file"]).name == Path(record["source"]).name]
