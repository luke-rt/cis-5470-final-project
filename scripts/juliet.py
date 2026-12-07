"""Load every available manifest test in the three imported Juliet CWE directories."""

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
POLICY = "all-c-cpp-v2"

# Test families whose bug pattern the analyzer is built to check, decided from the
# family name and the analyzer's design.
#  - CWE-190: signed int/int64_t arithmetic (checked via nsw). char/short operands
#    are promoted to int, so their overflow is a narrowing store, which is not
#    checked; unsigned arithmetic wraps and is not checked.
#  - CWE-121/122: explicit index or copy-loop accesses in user code, into a fixed
#    stack array or a constant-size malloc/calloc buffer. Library sinks (memcpy,
#    strcpy, strcat, snprintf, ...), ALLOCA storage (including CWE-121 CWE131_loop),
#    and C++ new[] storage (CWE-122 cpp_ families) are not modeled.
SUPPORTED = {
    190: r"(?:int|int64_t)_\w+",
    121: r"CWE129_\w+|CWE(?:193|805|806)_\w+_declare_loop",
    122: r"c_CWE129_\w+|c_CWE(?:193|805|806)_\w+_loop|CWE131_loop",
}
FLOW_VARIANT = re.compile(r"_\d+(?:[a-z]|_bad|_good\w*)?$")


def family(source):
    """`CWE121_..__CWE805_int_declare_loop_54a.c` -> `CWE805_int_declare_loop`."""
    stem = Path(source).name.split("__", 1)[-1].rsplit(".", 1)[0]
    return FLOW_VARIANT.sub("", stem)


def supported(test):
    return re.fullmatch(SUPPORTED[test["cwe"]], family(test["sources"][0])) is not None


def load_plan(root=JULIET):
    """Fail on incomplete sources/labels rather than treating them as safe tests."""
    required = [root / "manifest.xml", root / "testcasesupport" / "std_testcase.h",
                root / "testcasesupport" / "std_testcase_io.h"]
    required += [root / "testcases" / name for name in CATEGORIES]
    missing = [str(path) for path in required if not path.exists()]
    if missing:
        raise ValueError("incomplete Juliet installation; run scripts/setup_juliet.py; "
                         "missing: " + ", ".join(missing))

    by_name = {}
    for category in CATEGORIES:
        for path in sorted((root / "testcases" / category).rglob("*")):
            if path.suffix in {".c", ".cpp", ".h"}:
                by_name.setdefault(path.name, []).append(path)

    selected, missing_cases, seen = [], [], set()
    for _, element in ET.iterparse(root / "manifest.xml", events=("end",)):
        if element.tag != "testcase":
            continue
        files = element.findall("file")
        names = [Path(file.get("path", "").replace("\\", "/")).name for file in files]
        if not any(name in by_name for name in names):
            if any(name.startswith(tuple(CATEGORIES)) for name in names):
                missing_cases.append(names)
            element.clear()
            continue
        if any(len(by_name.get(name, [])) != 1 for name in names):
            raise ValueError(f"missing or ambiguous Juliet manifest files: {names}")
        paths = [by_name[name][0] for name in names]
        category = paths[0].relative_to(root / "testcases").parts[0]
        cwe, kind = CATEGORIES[category]
        sources, hashes, labels = [], {}, {}
        for file, path in zip(files, paths):
            if path in seen or path.relative_to(root / "testcases").parts[0] != category:
                raise ValueError(f"duplicate or mixed-category Juliet manifest files: {names}")
            seen.add(path)
            relative = path.relative_to(root / "testcases").as_posix()
            content = path.read_bytes()
            hashes[relative] = hashlib.sha256(content).hexdigest()
            if path.suffix in {".c", ".cpp"}:
                sources.append(relative)
            lines = set()
            for flaw in file.findall("flaw"):
                if flaw.get("name", "").startswith(f"CWE-{cwe}:"):
                    line = int(flaw.get("line", "0"))
                    if not 1 <= line <= len(content.splitlines()):
                        raise ValueError(f"invalid manifest flaw locations for {relative}")
                    lines.add(line)
            if lines:
                labels[relative] = sorted(lines)
        if not sources or not labels:
            raise ValueError(f"missing sources or manifest flaw locations: {names}")
        selected.append({"sources": sources, "cwe": cwe, "kind": kind,
                         "sha256": hashes, "flaw_lines": labels})
        element.clear()

    # Upstream's aggregate drivers are not individual test cases.
    unlisted = [str(path) for paths in by_name.values() for path in paths
                if path.suffix in {".c", ".cpp"} and path not in seen
                and path.name not in {"main.cpp", "main_linux.cpp"}]
    if unlisted or not selected:
        raise ValueError(f"missing manifest cases for Juliet sources: {unlisted}")

    return {"available": True, "policy": POLICY, "run_id": uuid4().hex,
            "selected": selected, "missing_cases": missing_cases,
            "manifest_sha256": hashlib.sha256((root / "manifest.xml").read_bytes()).hexdigest()}


def cases(plan):
    for test in plan["selected"]:
        for variant in ("bad", "good"):
            yield {"case": f"{test['sources'][0]}::{variant}", "sources": test["sources"],
                   "run_id": plan["run_id"], "source_sha256": test["sha256"],
                   "cwe": test["cwe"], "kind": test["kind"], "variant": variant,
                   "expected": test["flaw_lines"] if variant == "bad" else {}}


def target_findings(record):
    """Count warnings in any case file, including its own headers and companions."""
    names = {Path(path).name for path in record["source_sha256"]}
    return [finding for finding in record["findings"]
            if finding["kind"] == record["kind"]
            and Path(finding["file"]).name in names]
