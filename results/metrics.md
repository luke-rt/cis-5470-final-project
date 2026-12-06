# Current results

| config | bug kind | TP | FP | FN | precision | recall | analysis time (ms) |
|---|---|---:|---:|---:|---:|---:|---:|
| full | INT_OVERFLOW | 12 | 1 | 0 | 0.92 | 1.0 | 4.39 |
| full | OOB | 30 | 0 | 0 | 1.0 | 1.0 | 4.39 |
| no-refine | INT_OVERFLOW | 12 | 21 | 0 | 0.36 | 1.0 | 4.19 |
| no-refine | OOB | 30 | 15 | 0 | 0.67 | 1.0 | 4.19 |
| no-pointers | INT_OVERFLOW | 11 | 2 | 1 | 0.85 | 0.92 | 2.04 |
| no-pointers | OOB | 9 | 0 | 21 | 1.0 | 0.3 | 2.04 |
| no-const-heap | INT_OVERFLOW | 12 | 1 | 0 | 0.92 | 1.0 | 3.71 |
| no-const-heap | OOB | 20 | 0 | 10 | 1.0 | 0.67 | 3.71 |
| no-narrow | INT_OVERFLOW | 12 | 3 | 0 | 0.8 | 1.0 | 3.75 |
| no-narrow | OOB | 30 | 3 | 0 | 0.91 | 1.0 | 3.75 |
| no-subobject | INT_OVERFLOW | 12 | 1 | 0 | 0.92 | 1.0 | 4.42 |
| no-subobject | OOB | 28 | 0 | 2 | 1.0 | 0.93 | 4.42 |

Current mismatches (full):
- false positive INT_OVERFLOW: `intoverflow/05_loops_pointers_division.c:11`
