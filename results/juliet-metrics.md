# Juliet results

Selection policy: `baseline-c-v1`. 62 C sources, each compiled as a good and a bad case.

Scores count cases, not individual warning locations. A target-category warning in the test source flags that case. Good cases expect no target warnings; bad cases expect a target warning. Manifest locations are retained as evidence, but may identify an earlier buffer choice rather than the eventual access.

Failed compilations/analyses are counted separately and excluded from accuracy metrics. Other-category and support/header warnings remain in raw output and are counted in the CSV's other_warnings column.

| config | CWE | kind | cases | failed | TP | FP | FN | TN | precision | recall | analysis time (ms) |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| full | 190 | INT_OVERFLOW | 70 | 0 | 35 | 7 | 0 | 28 | 0.83 | 1.0 | 16.18 |
| full | 121 | OOB | 26 | 0 | 12 | 6 | 1 | 7 | 0.67 | 0.92 | 11.5 |
| full | 122 | OOB | 28 | 0 | 13 | 6 | 1 | 8 | 0.68 | 0.93 | 16.72 |
| no-refine | 190 | INT_OVERFLOW | 70 | 0 | 35 | 35 | 0 | 0 | 0.5 | 1.0 | 11.72 |
| no-refine | 121 | OOB | 26 | 0 | 13 | 13 | 0 | 0 | 0.5 | 1.0 | 10.56 |
| no-refine | 122 | OOB | 28 | 0 | 14 | 14 | 0 | 0 | 0.5 | 1.0 | 15.99 |
| no-pointers | 190 | INT_OVERFLOW | 70 | 0 | 35 | 7 | 0 | 28 | 0.83 | 1.0 | 5.99 |
| no-pointers | 121 | OOB | 26 | 0 | 8 | 4 | 5 | 9 | 0.67 | 0.62 | 4.41 |
| no-pointers | 122 | OOB | 28 | 0 | 4 | 4 | 10 | 10 | 0.5 | 0.29 | 5.67 |
| no-const-heap | 190 | INT_OVERFLOW | 70 | 0 | 35 | 7 | 0 | 28 | 0.83 | 1.0 | 7.72 |
| no-const-heap | 121 | OOB | 26 | 0 | 12 | 6 | 1 | 7 | 0.67 | 0.92 | 7.94 |
| no-const-heap | 122 | OOB | 28 | 0 | 4 | 4 | 10 | 10 | 0.5 | 0.29 | 13.2 |
| no-narrow | 190 | INT_OVERFLOW | 70 | 0 | 35 | 7 | 0 | 28 | 0.83 | 1.0 | 7.93 |
| no-narrow | 121 | OOB | 26 | 0 | 12 | 6 | 1 | 7 | 0.67 | 0.92 | 6.61 |
| no-narrow | 122 | OOB | 28 | 0 | 13 | 6 | 1 | 8 | 0.68 | 0.93 | 9.61 |
| no-subobject | 190 | INT_OVERFLOW | 70 | 0 | 35 | 7 | 0 | 28 | 0.83 | 1.0 | 7.59 |
| no-subobject | 121 | OOB | 26 | 0 | 12 | 6 | 1 | 7 | 0.67 | 0.92 | 8.01 |
| no-subobject | 122 | OOB | 28 | 0 | 13 | 6 | 1 | 8 | 0.68 | 0.93 | 12.71 |

Excluded source files (selection is independent of analyzer output):

- 55: alloca storage is not modeled
- 14328: non-baseline flow variant (including multi-file tests)
- 102: outside direct-index/loop families (e.g. library-copy or socket tests)
- 55: outside signed int/int64_t arithmetic input families
- 9397: C++ files

The detailed selection, source hashes, and manifest hash are in `results/raw/juliet/selection.json`.

Current mismatches and failures (full):
- false positive INT_OVERFLOW: `CWE190_Integer_Overflow/s02/CWE190_Integer_Overflow__int64_t_fscanf_square_01.c::good` (expected no target warning)
- false positive INT_OVERFLOW: `CWE190_Integer_Overflow/s02/CWE190_Integer_Overflow__int64_t_max_square_01.c::good` (expected no target warning)
- false positive INT_OVERFLOW: `CWE190_Integer_Overflow/s02/CWE190_Integer_Overflow__int64_t_rand_square_01.c::good` (expected no target warning)
- false positive INT_OVERFLOW: `CWE190_Integer_Overflow/s03/CWE190_Integer_Overflow__int_fgets_square_01.c::good` (expected no target warning)
- false positive INT_OVERFLOW: `CWE190_Integer_Overflow/s03/CWE190_Integer_Overflow__int_fscanf_square_01.c::good` (expected no target warning)
- false positive INT_OVERFLOW: `CWE190_Integer_Overflow/s03/CWE190_Integer_Overflow__int_max_square_01.c::good` (expected no target warning)
- false positive INT_OVERFLOW: `CWE190_Integer_Overflow/s04/CWE190_Integer_Overflow__int_rand_square_01.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_01.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_01.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s02/CWE121_Stack_Based_Buffer_Overflow__CWE193_char_declare_loop_01.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s03/CWE121_Stack_Based_Buffer_Overflow__CWE193_wchar_t_declare_loop_01.c::good` (expected no target warning)
- missed OOB: `CWE121_Stack_Based_Buffer_Overflow/s05/CWE121_Stack_Based_Buffer_Overflow__CWE805_struct_declare_loop_01.c::bad` (manifest lines [45])
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s06/CWE121_Stack_Based_Buffer_Overflow__CWE806_char_declare_loop_01.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s07/CWE121_Stack_Based_Buffer_Overflow__CWE806_wchar_t_declare_loop_01.c::good` (expected no target warning)
- false positive OOB: `CWE122_Heap_Based_Buffer_Overflow/s06/CWE122_Heap_Based_Buffer_Overflow__c_CWE129_fgets_01.c::good` (expected no target warning)
- false positive OOB: `CWE122_Heap_Based_Buffer_Overflow/s06/CWE122_Heap_Based_Buffer_Overflow__c_CWE129_fscanf_01.c::good` (expected no target warning)
- false positive OOB: `CWE122_Heap_Based_Buffer_Overflow/s06/CWE122_Heap_Based_Buffer_Overflow__c_CWE193_char_loop_01.c::good` (expected no target warning)
- false positive OOB: `CWE122_Heap_Based_Buffer_Overflow/s07/CWE122_Heap_Based_Buffer_Overflow__c_CWE193_wchar_t_loop_01.c::good` (expected no target warning)
- missed OOB: `CWE122_Heap_Based_Buffer_Overflow/s08/CWE122_Heap_Based_Buffer_Overflow__c_CWE805_struct_loop_01.c::bad` (manifest lines [44])
- false positive OOB: `CWE122_Heap_Based_Buffer_Overflow/s09/CWE122_Heap_Based_Buffer_Overflow__c_CWE806_char_loop_01.c::good` (expected no target warning)
- false positive OOB: `CWE122_Heap_Based_Buffer_Overflow/s09/CWE122_Heap_Based_Buffer_Overflow__c_CWE806_wchar_t_loop_01.c::good` (expected no target warning)
