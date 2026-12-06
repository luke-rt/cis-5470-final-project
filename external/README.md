# External benchmark sources

## NIST Juliet C/C++ 1.3

The local Juliet copy contains the complete CWE-190, CWE-121, and CWE-122
directories, including their C/C++ variants and companion headers. Test selection
for the analyzer is defined in `scripts/juliet.py`.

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
compiler/analyzer process and each local analyzer process.

### Selection

The initial `baseline-c-v1` selection uses baseline, single-file `_01.c` cases:

- CWE-190: signed `int`/`int64_t` addition, multiplication, squaring, and pre/post
  increment with max, random, `fscanf`, or `fgets` sources where provided.
- CWE-121/122: direct-index CWE-129 cases with large, random, `fscanf`, or `fgets`
  inputs, plus explicit copying-loop families that do not use `alloca`.

For the imported 1.3 suite this selects 62 sources (35 overflow, 13 stack, 14
heap). Selection is based on source families, independently of analyzer output.
C++ cases, other flow variants (including multi-file cases), unsigned/narrowing
overflow families, socket inputs, library-copy sinks, and `alloca` cases are outside
this initial selection. Exclusion reasons are recorded in
`results/raw/juliet/selection.json`. This is a subset evaluation, not a claim to
support the entire three-CWE suite.

### Compilation and ground truth

Each selected source is compiled twice with the existing LLVM 14 `-O0 -g` flags:
`OMITGOOD` selects the bad variant, and `OMITBAD` selects the good variants.
`INCLUDEMAIN` enables the corresponding entry point; the shared headers are found
through `testcasesupport/`. No test executable is run. Support function bodies
are not linked into these single-file analysis inputs; their calls retain the
analyzer's existing external-call behavior. Upstream sources are not edited.

The adapter reads `manifest.xml`, maps CWE-190 to `INT_OVERFLOW` and CWE-121/122 to
`OOB`, and validates the flaw locations. Missing or invalid selected-test labels
stop the run. The good compilation expects no warning of the target category;
the bad compilation expects at least one. A good compilation can contain several
safe helper functions and counts as one case.

Juliet uses **case-level scoring**, separately from the local benchmarks' existing
line-level scoring. Manifest locations sometimes identify the choice of an
undersized buffer, while our checker reports the eventual access. Therefore,
target-category warnings anywhere in the test source flag a Juliet case. This
measures detection of the bug class within the case, not exact localization.
Multiple warnings in a case count once. Other-category and support/header findings
are retained in the raw results and counted separately from target warnings.

### Results and failures

Juliet IR is written under `build/ll/juliet/`; per-configuration findings, statuses,
and error messages are under `results/raw/juliet/`. `selection.json` preserves
manifest labels, exclusion reasons, source hashes, and the manifest hash for that
run. The reporter uses this snapshot and rejects missing, duplicate, mismatched,
or stale case records, including results left over from an interrupted prior run.

Results are written to `results/juliet-metrics.md` and `results/juliet-metrics.csv`,
with separate rows for each CWE and ablation. Compilation errors, analyzer errors,
and timeouts are reported as failures and excluded from precision/recall; they do
not count as successful safe cases. The runner continues through such failures so
the report shows coverage for all selected cases. Inspect the failed count as well
as accuracy. The original results remain in `results/metrics.md` and `.csv`.

Regression checks for label handling, scoring, and failure accounting:

```sh
python3 -m unittest discover -s tests -v
```
