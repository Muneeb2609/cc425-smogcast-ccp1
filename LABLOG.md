# CC425 PDC — CCP-1 (SmogCast) Phase 1 Lab & Benchmark Log

## Hardware & Compiler Records

### Machine Specs — (Member1 - MUNEEB ur Rehman, 2026-12-12)
- **OS / Kernel:** MINGW64_NT-10.0-26200 3.6.9-01d6c708.x86_64 x86_64
- **Logical Processors:** 12
- **Compiler:** gcc.exe (Rev5, Built by MSYS2 project) 16.1.0
- **OpenMP Spec:** 202111
- **L1 Cache Line:** 64 bytes

### Machine Specs — (Member2 - Mubashir Hussain, 2026-12-12)
- **OS / Kernel:** MINGW64_NT-10.0-22631 3.6.12-50c44b7c.x86_64 x86_64
- **Logical Processors:** 12
- **Compiler:** gcc.exe (Rev7, Built by MSYS2 project) 16.2.0
- **OpenMP Spec:** 202111
- **L1 Cache Line:** 64 bytes

### Machine Specs — PC (Member 3 — Abdullah Shafiq, 2026-12-13)
- **OS / Kernel:** MINGW64_NT-10.0-26300 3.6.12-50c44b7c.x86_64 x86_64
- **Logical Processors:** 12
- **Compiler:** gcc.exe (Rev7, Built by MSYS2 project) 16.2.0
- **OpenMP Spec:** 202111
- **L1 Cache Line:** 64 bytes

## Verification & Scaling Log

| Date | Member | Tier | Grid | Threads (p) | Verified? | Best T_serial (s) | Best T_omp (s) | Speedup S | Eff E | Notes |
|---|---|---|---|---|---|---|---|---|---|---|
| 2026-12-13 | Member 3 | S | 120x120 | 1 | PASSED | 0.065000 | 0.068000 | 0.96 | 0.96 | Baseline check |
| 2026-12-12 | Member 2 | S | 120x120 | 4 | PASSED | 0.085000 | 0.108000 | 0.79 | 0.20 | Max err < 1e-11 |
| 2026-12-12 | Member 2 | M | 480x480 | 4 | PASSED | 0.643000 | 0.328000 | 1.96 | 0.49 | 6h run scaled x8 |
| 2026-12-13 | Member 3 | L | 1200x1200 | 4 | PASSED | 1.570000 | 0.780000 | 2.01 | 0.50 | 1h run scaled x48 |
| 2026-12-13 | Member 3 | XL | 2400x2400 | 4 | PASSED | 15.645000 | 9.117000 | 1.72 | 0.43 | 1h run scaled x48 |
