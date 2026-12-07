# Current results

| config | bug kind | TP | FP | FN | precision | recall | analysis time (ms) |
|---|---|---:|---:|---:|---:|---:|---:|
| full | INT_OVERFLOW | 16 | 1 | 0 | 0.94 | 1.0 | 2.07 |
| full | OOB | 35 | 0 | 0 | 1.0 | 1.0 | 2.07 |
| no-refine | INT_OVERFLOW | 16 | 22 | 0 | 0.42 | 1.0 | 1.9 |
| no-refine | OOB | 35 | 15 | 0 | 0.7 | 1.0 | 1.9 |
| no-pointers | INT_OVERFLOW | 15 | 4 | 1 | 0.79 | 0.94 | 0.86 |
| no-pointers | OOB | 10 | 0 | 25 | 1.0 | 0.29 | 0.86 |
| no-const-heap | INT_OVERFLOW | 16 | 1 | 0 | 0.94 | 1.0 | 1.7 |
| no-const-heap | OOB | 24 | 0 | 11 | 1.0 | 0.69 | 1.7 |
| no-narrow | INT_OVERFLOW | 16 | 3 | 0 | 0.84 | 1.0 | 2.41 |
| no-narrow | OOB | 35 | 3 | 0 | 0.92 | 1.0 | 2.41 |
| no-subobject | INT_OVERFLOW | 16 | 1 | 0 | 0.94 | 1.0 | 3.18 |
| no-subobject | OOB | 33 | 0 | 2 | 1.0 | 0.94 | 3.18 |
| no-interproc | INT_OVERFLOW | 16 | 6 | 0 | 0.73 | 1.0 | 1.99 |
| no-interproc | OOB | 31 | 1 | 4 | 0.97 | 0.89 | 1.99 |

Current mismatches (full):
- false positive INT_OVERFLOW: `intoverflow/05_loops_pointers_division.c:11`
