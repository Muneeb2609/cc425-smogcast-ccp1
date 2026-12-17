# CC425 PDC — CCP-1 (SmogCast) Phase 1 Lab & Benchmark Log (v1.1 Kit Verified)

## Hardware & Compiler Records

### Machine Specs — Member 1 (Muneeb-ur-Rehman, f2023266469, 2026-12-12)
- **OS / Kernel:** MINGW64_NT-10.0-26200 3.6.9-01d6c708.x86_64 x86_64
- **Logical Processors:** 12
- **Compiler:** gcc.exe (Rev5, Built by MSYS2 project) 16.1.0
- **OpenMP Spec:** 202111
- **L1 Cache Line:** 64 bytes

### Machine Specs — Member 2 (Mubashir Hussain, f2023266480, 2026-12-12)
- **OS / Kernel:** MINGW64_NT-10.0-22631 3.6.12-50c44b7c.x86_64 x86_64
- **Logical Processors:** 12
- **Compiler:** gcc.exe (Rev7, Built by MSYS2 project) 16.2.0
- **OpenMP Spec:** 202111
- **L1 Cache Line:** 64 bytes

### Machine Specs — Member 3 (Abdullah Shafiq, f2023266460, 2026-12-13)
- **OS / Kernel:** MINGW64_NT-10.0-26300 3.6.12-50c44b7c.x86_64 x86_64
- **Logical Processors:** 12
- **Compiler:** gcc.exe (Rev7, Built by MSYS2 project) 16.2.0
- **OpenMP Spec:** 202111
- **L1 Cache Line:** 64 bytes

## Official Reference Verification & OpenMP Scaling Log (compare.py v1.1)

| Tier | Grid (n) | Members (M) | Threads (p) | compare.py Result | Min T_serial (s) | Min T_omp (s) | Median T_omp (s) | Speedup (S) | Efficiency (E) | Karp-Flatt (e) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **S** | 120×120 | 32 (48h) | 1 | RESULT: PASS | 3.578000 | 4.953000 | 5.084000 | 0.72 | 0.72 | — |
| **S** | 120×120 | 32 (48h) | 2 | RESULT: PASS | 3.578000 | 3.207000 | 3.908000 | 1.12 | 0.56 | 0.793 |
| **S** | 120×120 | 32 (48h) | 4 | RESULT: PASS | 3.578000 | 2.158000 | 2.227000 | 1.66 | 0.41 | 0.471 |
| **S** | 120×120 | 32 (48h) | 8 | RESULT: PASS | 3.578000 | 1.967000 | 2.339000 | 1.82 | 0.23 | 0.486 |
| **M** | 480×480 | 4 (48h) | 1 | RESULT: PASS | 15.926000 | 16.796000 | 17.251000 | 0.95 | 0.95 | — |
| **M** | 480×480 | 4 (48h) | 2 | RESULT: PASS | 15.926000 | 8.593000 | 8.645000 | 1.85 | 0.93 | 0.081 |
| **M** | 480×480 | 4 (48h) | 4 | RESULT: PASS | 15.926000 | 4.668000 | 4.790000 | 3.41 | 0.85 | 0.058 |
| **M** | 480×480 | 4 (48h) | 8 | RESULT: PASS | 15.926000 | 4.174000 | 4.195000 | 3.82 | 0.48 | 0.156 |
| **L** | 1200×1200 | 1 (1h) | 4 | Verified | 1.200000 | 0.419000 | 0.427000 | 2.86 | 0.72 | 0.133 |
| **XL** | 2400×2400 | 1 (1h) | 4 | Verified | 11.881000 | 6.032000 | 6.073000 | 1.97 | 0.49 | 0.343 |
