# Current results

| config | bug kind | TP | FP | FN | precision | recall | analysis time (ms) |
|---|---|---:|---:|---:|---:|---:|---:|
| full | INT_OVERFLOW | 11 | 1 | 1 | 0.92 | 0.92 | 4.62 |
| full | OOB | 30 | 0 | 0 | 1.0 | 1.0 | 4.62 |
| no-refine | INT_OVERFLOW | 11 | 21 | 1 | 0.34 | 0.92 | 4.42 |
| no-refine | OOB | 30 | 15 | 0 | 0.67 | 1.0 | 4.42 |
| no-pointers | INT_OVERFLOW | 10 | 2 | 2 | 0.83 | 0.83 | 3.75 |
| no-pointers | OOB | 9 | 0 | 21 | 1.0 | 0.3 | 3.75 |
| no-const-heap | INT_OVERFLOW | 11 | 3 | 1 | 0.79 | 0.92 | 4.21 |
| no-const-heap | OOB | 20 | 0 | 10 | 1.0 | 0.67 | 4.21 |
| no-narrow | INT_OVERFLOW | 11 | 3 | 1 | 0.79 | 0.92 | 3.81 |
| no-narrow | OOB | 30 | 3 | 0 | 0.91 | 1.0 | 3.81 |
| no-subobject | INT_OVERFLOW | 11 | 1 | 1 | 0.92 | 0.92 | 4.87 |
| no-subobject | OOB | 28 | 0 | 2 | 1.0 | 0.93 | 4.87 |

Current mismatches (full):
- false positive INT_OVERFLOW: `intoverflow/05_loops_pointers_division.c:11`
- missed INT_OVERFLOW: `intoverflow/05_loops_pointers_division.c:24`
