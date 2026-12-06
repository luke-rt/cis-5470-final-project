#!/usr/bin/env python3
"""Copy the three Juliet CWE categories and upstream support into external/juliet."""

import argparse
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEST = ROOT / "external" / "juliet"
CATEGORIES = (
    "CWE190_Integer_Overflow",
    "CWE121_Stack_Based_Buffer_Overflow",
    "CWE122_Heap_Based_Buffer_Overflow",
)
DIRECTORIES = [*(Path("testcases") / name for name in CATEGORIES),
               Path("testcasesupport"), Path("doc")]
FILES = (
    "Makefile",
    "compile_all.bat",
    "create_per_cwe_files.py",
    "manifest.xml",
    "py_common.py",
    "run_analysis_example_tool.py",
    "update_main_cpp_and_testcases_h.py",
)
SUPPORT_FILES = (
    "std_testcase.h", "std_testcase_io.h", "io.c", "std_thread.h", "std_thread.c",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--source", type=Path, default=ROOT.parent / "NIST_juliet",
        help="extracted Juliet C/C++ 1.3 root (default: ../NIST_juliet)",
    )
    args = parser.parse_args()
    source = args.source.expanduser().resolve()
    if source == DEST.resolve():
        parser.error("source must be separate from external/juliet")

    missing = [str(path) for path in DIRECTORIES if not (source / path).is_dir()]
    missing += [name for name in FILES if not (source / name).is_file()]
    missing += [f"testcasesupport/{name}" for name in SUPPORT_FILES
                if not (source / "testcasesupport" / name).is_file()]
    if missing:
        parser.error(f"incomplete Juliet source at {source}; missing: {', '.join(missing)}")

    DEST.mkdir(parents=True, exist_ok=True)
    for path in DIRECTORIES:
        shutil.copytree(source / path, DEST / path, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns(".DS_Store", "__pycache__", "*.pyc"))
    for name in FILES:
        shutil.copy2(source / name, DEST / name)

    print(f"Copied Juliet from {source} to {DEST}")
    for name in CATEGORIES:
        directory = DEST / "testcases" / name
        print(f"  {name}: {sum(1 for _ in directory.rglob('*.c'))} C files, "
              f"{sum(1 for _ in directory.rglob('*.cpp'))} C++ files")
    print("Included shared support, documentation, manifest, and upstream helpers.")


if __name__ == "__main__":
    main()
