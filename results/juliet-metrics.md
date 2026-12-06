# Juliet results

Selection policy: `baseline-c-v1`. 62 C sources, each compiled as a good and a bad case.

Scores count cases, not individual warning locations. A target-category warning in the test source flags that case. Good cases expect no target warnings; bad cases expect a target warning. Manifest locations are retained as evidence, but may identify an earlier buffer choice rather than the eventual access.

Failed compilations/analyses are counted separately and excluded from accuracy metrics. Other-category and support/header warnings remain in raw output and are counted in the CSV's other_warnings column.

| config | CWE | kind | cases | failed | TP | FP | FN | TN | precision | recall | analysis time (ms) |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| full | 190 | INT_OVERFLOW | 70 | 0 | 35 | 0 | 0 | 35 | 1.0 | 1.0 | 3.83 |
| full | 121 | OOB | 26 | 0 | 12 | 0 | 1 | 13 | 1.0 | 0.92 | 5.61 |
| full | 122 | OOB | 28 | 0 | 13 | 0 | 1 | 14 | 1.0 | 0.93 | 10.13 |
| no-refine | 190 | INT_OVERFLOW | 70 | 0 | 35 | 35 | 0 | 0 | 0.5 | 1.0 | 3.48 |
| no-refine | 121 | OOB | 26 | 0 | 13 | 13 | 0 | 0 | 0.5 | 1.0 | 6.9 |
| no-refine | 122 | OOB | 28 | 0 | 14 | 14 | 0 | 0 | 0.5 | 1.0 | 13.43 |
| no-pointers | 190 | INT_OVERFLOW | 70 | 0 | 35 | 0 | 0 | 35 | 1.0 | 1.0 | 2.9 |
| no-pointers | 121 | OOB | 26 | 0 | 8 | 4 | 5 | 9 | 0.67 | 0.62 | 2.81 |
| no-pointers | 122 | OOB | 28 | 0 | 4 | 4 | 10 | 10 | 0.5 | 0.29 | 4.15 |
| no-const-heap | 190 | INT_OVERFLOW | 70 | 0 | 35 | 0 | 0 | 35 | 1.0 | 1.0 | 3.7 |
| no-const-heap | 121 | OOB | 26 | 0 | 12 | 0 | 1 | 13 | 1.0 | 0.92 | 5.69 |
| no-const-heap | 122 | OOB | 28 | 0 | 2 | 2 | 12 | 12 | 0.5 | 0.14 | 7.28 |
| no-narrow | 190 | INT_OVERFLOW | 70 | 0 | 35 | 0 | 0 | 35 | 1.0 | 1.0 | 4.09 |
| no-narrow | 121 | OOB | 26 | 0 | 12 | 0 | 1 | 13 | 1.0 | 0.92 | 5.94 |
| no-narrow | 122 | OOB | 28 | 0 | 13 | 0 | 1 | 14 | 1.0 | 0.93 | 8.09 |
| no-subobject | 190 | INT_OVERFLOW | 70 | 0 | 35 | 0 | 0 | 35 | 1.0 | 1.0 | 3.92 |
| no-subobject | 121 | OOB | 26 | 0 | 12 | 0 | 1 | 13 | 1.0 | 0.92 | 5.75 |
| no-subobject | 122 | OOB | 28 | 0 | 13 | 0 | 1 | 14 | 1.0 | 0.93 | 10.29 |
| no-interproc | 190 | INT_OVERFLOW | 70 | 0 | 35 | 0 | 0 | 35 | 1.0 | 1.0 | 2.54 |
| no-interproc | 121 | OOB | 26 | 0 | 12 | 0 | 1 | 13 | 1.0 | 0.92 | 3.34 |
| no-interproc | 122 | OOB | 28 | 0 | 13 | 0 | 1 | 14 | 1.0 | 0.93 | 5.58 |

Excluded source files (selection is independent of analyzer output):

- 55: alloca storage is not modeled
- 14328: non-baseline flow variant (including multi-file tests)
- 102: outside direct-index/loop families (e.g. library-copy or socket tests)
- 55: outside signed int/int64_t arithmetic input families
- 9397: C++ files

The detailed selection, source hashes, and manifest hash are in `results/raw/juliet/selection.json`.

Current mismatches and failures (full):
- missed OOB: `CWE121_Stack_Based_Buffer_Overflow/s05/CWE121_Stack_Based_Buffer_Overflow__CWE805_struct_declare_loop_01.c::bad` (manifest lines [45])
- missed OOB: `CWE122_Heap_Based_Buffer_Overflow/s08/CWE122_Heap_Based_Buffer_Overflow__c_CWE805_struct_loop_01.c::bad` (manifest lines [44])
