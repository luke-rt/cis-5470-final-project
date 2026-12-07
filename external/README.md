# External benchmark sources

## NIST Juliet C/C++ 1.3

The local Juliet copy contains the complete CWE-190, CWE-121, and CWE-122
directories, including their C/C++ variants and companion headers. The runner
loads their test groups directly from the upstream manifest in `scripts/juliet.py`.

### Populate the local copy

Extract the archive so its root contains `testcases/`, `testcasesupport/`, and
`doc/`. From the project root, run:

```sh
python3 scripts/setup_juliet.py
```

The default source is the sibling directory `../NIST_juliet`. To use a different
extraction:

```sh
python3 scripts/setup_juliet.py --source /path/to/extracted/juliet
```

The script copies files into this layout:

```text
external/juliet/
  testcases/
    CWE190_Integer_Overflow/
    CWE121_Stack_Based_Buffer_Overflow/
    CWE122_Heap_Based_Buffer_Overflow/
  testcasesupport/
  doc/
  manifest.xml
  ... upstream Makefile, batch file, and Python helpers
```

### Support and metadata

The complete `testcasesupport/` directory is retained.

## Run and score Juliet

```sh
./docker.sh make all                  # local benchmarks and Juliet, all configurations
./docker.sh make all SUITE=local       # existing EXPECT-annotated benchmarks only
./docker.sh make all SUITE=juliet      # Juliet only
./docker.sh make eval SUITE=juliet     # rescore an existing Juliet run
```

Without a local Juliet installation, the default `SUITE=all` runs the existing
benchmarks and reports that Juliet was skipped. Explicit `SUITE=juliet` requires
setup to be complete. `TIMEOUT=30` sets the time limit in seconds for each Juliet
compiler, linker, or analyzer process and each local analyzer process.
`JOBS=4` controls how many Juliet variants are processed concurrently. Each variant
is compiled once and analyzed under every configuration before its temporary IR
is deleted.

### Cases

The `all-c-cpp-v2` policy includes every available manifest case in CWE-190,
CWE-121, and CWE-122. There are no exclusions by analysis feature, source family,
flow variant, or language: C++, unsigned arithmetic, library-copy sinks, socket
inputs, `alloca`, and nonconstant allocation expressions are included.

The imported suite contains 14,826 cases: 3,960 CWE-190, 4,944 CWE-121, and 5,922
CWE-122. These use 23,945 C/C++ source files plus their companion headers. The
manifest determines which files form one case, including multi-file C and C++
cases. Only the upstream aggregate drivers (`main.cpp` / `main_linux.cpp`) are not
individual tests. Sources missing from the manifest and partially missing groups
stop planning rather than being silently dropped.

Every case is analyzed, and the report scores two scopes. **All cases** uses every
case. **Supported families** keeps only the test families whose bug pattern the analyzer
is built to check, as listed in `SUPPORTED` in `scripts/juliet.py`. Families are chosen
by name and the analyzer's design, never by its results:

- CWE-190: signed `int`/`int64_t` arithmetic. `char`/`short` operands are promoted
  to `int`, so their overflow happens in a narrowing store, which is not checked.
  Unsigned arithmetic wraps and is not checked either.
- CWE-121/122: explicit index (`CWE129_*`) and copy-loop (`*_loop`) accesses into
  fixed stack arrays or constant-size `malloc` buffers. Library sinks (`memcpy`,
  `strcpy`, `strcat`, `snprintf`, ...), `ALLOCA` storage, and C++ `new[]` storage
  are not modeled.

Supported families keep every flow variant, input source, and language. Changing the
scope only requires rescoring (`python3 scripts/metrics.py --suite juliet`), not a rerun.

The upstream manifest also references 24 cases whose files are entirely absent
from the installed distribution. These unavailable entries are preserved in
`selection.json` as `missing_cases`, reported separately, and not scored.
All available case sources are covered.

### Compilation and ground truth

Each case is compiled twice with the existing LLVM 14 `-O0 -g` flags:
`OMITGOOD` selects the bad variant, and `OMITBAD` selects the good variants.
`INCLUDEMAIN` enables the corresponding entry point; the shared headers are found
through `testcasesupport/`. C sources use `clang`; C++ sources use `clang++`.
Companion source files are compiled separately and combined with `llvm-link`
(or `llvm-link-14`) into one analysis module. Case headers are included normally,
not compiled as separate translation units. No test executable is run. Shared
support function bodies are not linked; their calls retain the analyzer's existing
external-call behavior. Upstream sources are not edited.

The adapter reads `manifest.xml`, maps CWE-190 to `INT_OVERFLOW` and CWE-121/122 to
`OOB`, and validates the flaw locations. Missing or invalid selected-test labels
stop the run. The good compilation expects no warning of the target category;
the bad compilation expects at least one. A good compilation can contain several
safe helper functions and counts as one case.

Juliet uses **case-level scoring**, separately from the local benchmarks' existing
line-level scoring. Manifest locations sometimes identify the choice of an
undersized buffer, while our checker reports the eventual access. Therefore,
target-category warnings in any of the case's source files or own headers flag it.
This measures detection of the bug class within the case, not exact localization.
Multiple warnings in a case count once. Other-category and shared-support findings
are retained in the raw results and counted separately from target warnings.

### Results and failures

Per-configuration findings, statuses, and error messages are under
`results/raw/juliet/`. `selection.json` preserves manifest groups, labels,
source/header hashes, unavailable manifest entries, and the manifest hash for that
run. The reporter uses this snapshot and rejects missing, duplicate, mismatched,
or stale case records, including results left over from an interrupted prior run.

Results are written to `results/juliet-metrics.md` and `results/juliet-metrics.csv`,
with separate rows for each CWE and ablation. Compilation/link errors, analyzer
errors, and timeouts are reported as failures and excluded from precision/recall; they do
not count as successful safe cases. Successfully analyzed buggy cases that produce
no target warning count as misses, including unsupported analysis features.
The runner continues through failures so the report shows coverage for all cases.
Inspect the failed count as well
as accuracy. The Markdown report shows the first 100 mismatches; all cases remain
in the raw JSONL files. Old subset results must be rerun before scoring under the
new policy. Local benchmark results remain in `results/metrics.md` and `.csv`.

Regression checks for label handling, scoring, and failure accounting:

```sh
python3 -m unittest discover -s tests -v
```
