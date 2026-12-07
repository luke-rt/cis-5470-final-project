# Juliet results

Selection policy: `all-c-cpp-v2`. 14826 manifest cases, each compiled as a good and a bad variant. All available C/C++ cases in CWE-190, CWE-121, and CWE-122 are included, with no feature exclusions.

Scores count cases, not individual warning locations. A target-category warning in any of the case's files flags that case. Good cases expect no target warnings; bad cases expect a target warning. Manifest locations are retained as evidence, but may identify an earlier buffer choice rather than the eventual access. The table counts good and bad variants separately.

Failed compilations/analyses are counted separately and excluded from accuracy metrics. Other-category and shared-support warnings remain in raw output and are counted in the CSV's other_warnings column.

## Supported families

Only test families whose bug pattern the analyzer is built to check (`SUPPORTED` in `scripts/juliet.py`, chosen by family name, not by results): signed `int`/`int64_t` arithmetic for CWE-190; explicit index and copy-loop accesses into fixed stack arrays or constant-size `malloc` buffers for CWE-121/122. All flow variants, input sources, and languages of those families are kept. Manifest cases in scope: 1980 CWE-190, 664 CWE-121, 768 CWE-122.

| config | CWE | kind | cases | failed | TP | FP | FN | TN | precision | recall | analysis time (ms) |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| full | 190 | INT_OVERFLOW | 3960 | 0 | 1980 | 837 | 0 | 1143 | 0.7 | 1.0 | 2115.97 |
| full | 121 | OOB | 1328 | 0 | 552 | 242 | 112 | 422 | 0.7 | 0.83 | 1307.9 |
| full | 122 | OOB | 1536 | 0 | 622 | 242 | 146 | 526 | 0.72 | 0.81 | 2618.12 |
| no-refine | 190 | INT_OVERFLOW | 3960 | 0 | 1980 | 1980 | 0 | 0 | 0.5 | 1.0 | 2112.31 |
| no-refine | 121 | OOB | 1328 | 0 | 664 | 664 | 0 | 0 | 0.5 | 1.0 | 1393.73 |
| no-refine | 122 | OOB | 1536 | 0 | 768 | 768 | 0 | 0 | 0.5 | 1.0 | 3154.7 |
| no-pointers | 190 | INT_OVERFLOW | 3960 | 0 | 1980 | 963 | 0 | 1017 | 0.67 | 1.0 | 938.57 |
| no-pointers | 121 | OOB | 1328 | 0 | 464 | 372 | 200 | 292 | 0.56 | 0.7 | 530.12 |
| no-pointers | 122 | OOB | 1536 | 0 | 288 | 288 | 480 | 480 | 0.5 | 0.38 | 1008.9 |
| no-const-heap | 190 | INT_OVERFLOW | 3960 | 0 | 1980 | 837 | 0 | 1143 | 0.7 | 1.0 | 2107.57 |
| no-const-heap | 121 | OOB | 1328 | 0 | 552 | 242 | 112 | 422 | 0.7 | 0.83 | 1307.37 |
| no-const-heap | 122 | OOB | 1536 | 0 | 192 | 192 | 576 | 576 | 0.5 | 0.25 | 2200.24 |
| no-narrow | 190 | INT_OVERFLOW | 3960 | 0 | 1980 | 837 | 0 | 1143 | 0.7 | 1.0 | 2040.44 |
| no-narrow | 121 | OOB | 1328 | 0 | 552 | 242 | 112 | 422 | 0.7 | 0.83 | 1056.56 |
| no-narrow | 122 | OOB | 1536 | 0 | 622 | 242 | 146 | 526 | 0.72 | 0.81 | 2022.07 |
| no-subobject | 190 | INT_OVERFLOW | 3960 | 0 | 1980 | 837 | 0 | 1143 | 0.7 | 1.0 | 2119.2 |
| no-subobject | 121 | OOB | 1328 | 0 | 552 | 242 | 112 | 422 | 0.7 | 0.83 | 1299.34 |
| no-subobject | 122 | OOB | 1536 | 0 | 622 | 242 | 146 | 526 | 0.72 | 0.81 | 2631.32 |
| no-interproc | 190 | INT_OVERFLOW | 3960 | 0 | 1980 | 1071 | 0 | 909 | 0.65 | 1.0 | 800.73 |
| no-interproc | 121 | OOB | 1328 | 0 | 510 | 276 | 154 | 388 | 0.65 | 0.77 | 511.73 |
| no-interproc | 122 | OOB | 1536 | 0 | 531 | 276 | 237 | 492 | 0.66 | 0.69 | 1117.85 |

## All cases

Every available case, including library-call sinks (`memcpy`, `strcpy`, ...), `alloca`/`new[]` storage, and unsigned or narrow integer types, which the analyzer does not model and which count as misses.

| config | CWE | kind | cases | failed | TP | FP | FN | TN | precision | recall | analysis time (ms) |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| full | 190 | INT_OVERFLOW | 7920 | 0 | 2412 | 1269 | 1548 | 2691 | 0.66 | 0.61 | 3795.2 |
| full | 121 | OOB | 9888 | 0 | 844 | 338 | 4100 | 4606 | 0.71 | 0.17 | 6517.39 |
| full | 122 | OOB | 11844 | 0 | 1048 | 434 | 4874 | 5488 | 0.71 | 0.18 | 10170.76 |
| no-refine | 190 | INT_OVERFLOW | 7920 | 0 | 2448 | 2448 | 1512 | 1512 | 0.5 | 0.62 | 3798.58 |
| no-refine | 121 | OOB | 9888 | 0 | 1436 | 1240 | 3508 | 3704 | 0.54 | 0.29 | 6750.97 |
| no-refine | 122 | OOB | 11844 | 0 | 1722 | 1488 | 4200 | 4434 | 0.54 | 0.29 | 11140.45 |
| no-pointers | 190 | INT_OVERFLOW | 7920 | 0 | 2412 | 1395 | 1548 | 2565 | 0.63 | 0.61 | 1674.58 |
| no-pointers | 121 | OOB | 9888 | 0 | 640 | 548 | 4304 | 4396 | 0.54 | 0.13 | 2107.06 |
| no-pointers | 122 | OOB | 11844 | 0 | 576 | 576 | 5346 | 5346 | 0.5 | 0.1 | 3619.35 |
| no-const-heap | 190 | INT_OVERFLOW | 7920 | 0 | 2412 | 1269 | 1548 | 2691 | 0.66 | 0.61 | 3821.44 |
| no-const-heap | 121 | OOB | 9888 | 0 | 844 | 338 | 4100 | 4606 | 0.71 | 0.17 | 6530.78 |
| no-const-heap | 122 | OOB | 11844 | 0 | 384 | 384 | 5538 | 5538 | 0.5 | 0.06 | 9581.41 |
| no-narrow | 190 | INT_OVERFLOW | 7920 | 0 | 2412 | 1269 | 1548 | 2691 | 0.66 | 0.61 | 3655.82 |
| no-narrow | 121 | OOB | 9888 | 0 | 844 | 338 | 4100 | 4606 | 0.71 | 0.17 | 5952.77 |
| no-narrow | 122 | OOB | 11844 | 0 | 1048 | 434 | 4874 | 5488 | 0.71 | 0.18 | 8876.18 |
| no-subobject | 190 | INT_OVERFLOW | 7920 | 0 | 2412 | 1269 | 1548 | 2691 | 0.66 | 0.61 | 3808.7 |
| no-subobject | 121 | OOB | 9888 | 0 | 844 | 338 | 4100 | 4606 | 0.71 | 0.17 | 6542.51 |
| no-subobject | 122 | OOB | 11844 | 0 | 1048 | 434 | 4874 | 5488 | 0.71 | 0.18 | 10307.75 |
| no-interproc | 190 | INT_OVERFLOW | 7920 | 0 | 2412 | 1503 | 1548 | 2457 | 0.62 | 0.61 | 1369.84 |
| no-interproc | 121 | OOB | 9888 | 0 | 753 | 372 | 4191 | 4572 | 0.67 | 0.15 | 2135.32 |
| no-interproc | 122 | OOB | 11844 | 0 | 870 | 468 | 5052 | 5454 | 0.65 | 0.15 | 3787.51 |

The manifest groups, source/header hashes, and manifest hash are in `results/raw/juliet/selection.json`.

Manifest entries with all files absent from the installed suite: 24. These unavailable cases are listed in selection.json and are not scored.

Current mismatches and failures (full, supported families): 1579. First 100 shown; every case is recorded in `results/raw/juliet/full.jsonl`.
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_01.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_02.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_03.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_04.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_05.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_06.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_07.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_08.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_09.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_10.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_11.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_12.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_13.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_14.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_15.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_16.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_17.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_18.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_21.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_22a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_31.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_32.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_33.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_34.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_41.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_42.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_43.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_44.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_45.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_51a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_52a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_53a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_54a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_61a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_62a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_63a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_64a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_65a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_66a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_67a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_68a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_72a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_73a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_74a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_81_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_82_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_83_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_connect_socket_84_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_22a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_34.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_44.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_45.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_51a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_52a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_53a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_54a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_63a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_64a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_65a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_66a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_67a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_68a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_72a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_73a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_74a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_81_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_82_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_83_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fgets_84_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_22a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_34.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_44.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_45.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_51a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_52a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_53a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_54a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_63a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_64a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_65a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_66a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_67a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_68a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_72a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_73a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_74a.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_81_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_82_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_83_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_fscanf_84_bad.cpp::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_22a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_34.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_44.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_45.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_51a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_52a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_53a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_54a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_63a.c::good` (expected no target warning)
- false positive OOB: `CWE121_Stack_Based_Buffer_Overflow/s01/CWE121_Stack_Based_Buffer_Overflow__CWE129_large_64a.c::good` (expected no target warning)
