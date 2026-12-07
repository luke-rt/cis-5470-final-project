# Static detection of integer overflows and out-of-bounds accesses

This is the CIS 5470 final project.

For local NIST Juliet benchmark sources, see [external benchmark setup](external/README.md).

It primarily extends the Lab 6 dataflow analysis. Instead of tracking whether a value is zero, it tracks the **range** of each integer variable, `[min, max]`, and uses those ranges to flag two kinds of bugs:

- **Integer overflow:** a signed `+`, `-`, `*` whose result range doesn't fit in the type. For example, `x + 1` where `x` may be `INT_MAX`.
- **Out-of-bounds (OOB) access:** an access to a fixed-size stack object or constant-size heap array that may fall outside it. Array fields in structs and inner dimensions of 2D arrays are checked separately.

## How to run

```sh
./docker.sh make all     # build, run all benchmarks, print precision/recall
./docker.sh make demo    # print the variable ranges for one benchmark
```

`make all` also evaluates all installed Juliet cases in the three CWE categories
and writes separate `results/juliet-metrics.md` / `.csv` reports. Use `SUITE=local` for only the existing
benchmarks or `SUITE=juliet` for only Juliet. See the
[Juliet selection and scoring notes](external/README.md#run-and-score-juliet).

`docker.sh` runs the command in the course container (LLVM 14). To analyze a single file by hand:

```sh
clang -emit-llvm -S -g -O0 -Xclang -disable-O0-optnone -fno-discard-value-names f.c -o f.ll
opt -load-pass-plugin=analyzer/build/IntervalPass.so -passes=interval -disable-output f.ll
```

### Feature ablations

All features are enabled by default. Features can be disabled with pass options:

- branch refinement: `no-refine`
- narrowing: `no-narrow`
- pointer aliasing: `no-pointers`
- constant-size heap arrays: `no-const-heap`
- struct field / inner array bounds: `no-subobject`
- interprocedural analysis: `no-interproc`

Note that heap tracking requires pointer analysis; disabling pointer analysis also disables heap tracking.

```sh
# Inspect a pointer benchmark with pointer analysis disabled.
./docker.sh make demo BENCH=benchmarks/oob/06_pointers.c PASS_OPTS='dump;no-pointers'

# Combine ablation options.
./docker.sh make demo BENCH=benchmarks/oob/06_pointers.c PASS_OPTS='dump;no-pointers;no-refine'

# The equivalent option when invoking opt directly.
opt -load-pass-plugin=analyzer/build/IntervalPass.so -passes='interval<no-pointers;stats>' -disable-output f.ll
```

To inspect heap-array checks, use `BENCH=benchmarks/oob/07_const_heap.c` with
`make demo`. Set `PASS_OPTS='dump;no-const-heap'` to disable heap tracking.

## How it works

```
                                                                         ┌─▶ overflow detector ─┐
C file ──clang──▶ LLVM IR ──▶ range analysis (worklist, as in Lab 6) ──▶ In/Out states        ├─▶ findings (JSON)
                                                                         └─▶ OOB detector ──────┘        │
                     benchmarks with // EXPECT annotations ──▶ scripts/metrics.py ◀──────────────────────┘
```

1. **Ranges.** Each variable gets an interval. For example, `getchar()` returns `[-1, 255]`, and a function argument can be any `int`.
2. **Branch conditions.** Inside `if (i < 10)`, the range of `i` is cut down to `i ≤ 9`. In the `else` branch it is `i ≥ 10`. This is what makes a bounds check count. Unsigned compares and `!=` are handled too.
3. **Loops.** Iteration continues until the ranges stop changing. If a variable's range keeps growing at a loop header, it jumps to the type's min or max (**widening**). A bounded **narrowing** phase then attempts to recover tighter bounds and propagates them beyond loop exits.
4. **Pointers.** Track the memory objects each pointer may target, together with byte-offset ranges. Pointer copies, casts, indirect loads/stores, and branch merges propagate this information. A write to one definite scalar slot replaces its range; a write that may target several slots joins the old and new ranges. Offsets also keep a stride, so a pointer that moves by whole elements stays aligned. Pointer offsets widen at loop headers too, and pointer comparisons like `p < end` refine them. Allocation sizes come from fixed-size stack objects or constant `malloc`/`calloc` sizes.
5. **Detectors.** After the ranges settle, the analysis keeps only each block's In/Out state. The two detectors are independent. The overflow detector checks arithmetic ranges. The OOB detector checks array access offsets. Bounds checks account for the width of the load/store, including through aliases. Each array index in a `getelementptr` is also checked against its own array.

| file | role |
|---|---|
| `analyzer/src/Interval.cpp` | the `[min, max]` type: join, widen, `+ - * /` |
| `analyzer/src/MemoryObjects.cpp` | allocation identities and byte capacities for stack and heap objects |
| `analyzer/src/ChaoticIteration.cpp` | worklist algorithm and widening at loop headers |
| `analyzer/src/Narrowing.cpp` | bounded narrowing passes after widening |
| `analyzer/src/Transfer.cpp` | what each instruction does to the ranges |
| `analyzer/src/Pointers.cpp` | local pointer targets, byte offsets, and indirect memory accesses |
| `analyzer/src/Refine.cpp` | branch refinement using `if` and loop conditions |
| `analyzer/src/Interprocedural.cpp` | per-call-site callee analysis: argument/return ranges, shared memory, recursion |
| `analyzer/src/IntervalAnalysis.cpp` | pass entry point: root functions, pass options, JSON findings output |
| `analyzer/include/Detectors.h` | the detector interface and the two detectors |
| `analyzer/src/OverflowDetector.cpp` | the integer overflow check |
| `analyzer/src/OOBDetector.cpp` | the whole-object and inner-array bounds checks |
| `benchmarks/` | small programs with annotated ground truth for testing current and upcoming analysis features |
| `scripts/` | runs the benchmarks and computes precision/recall |
