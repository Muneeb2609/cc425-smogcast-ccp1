# CC425 PDC — CCP-1 (SmogCast) Phase 1 Lab & Benchmark Log

## Hardware & Compiler Records
[PASTE OUTPUT OF ./scripts/get_specs.sh FOR ALL 3 MEMBERS HERE]

## Verification & Scaling Log

| Date | Member | Tier | Grid | Threads (p) | Verified? | Best T_serial (s) | Best T_omp (s) | Speedup S | Eff E | Notes |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 2026-12-12 | Member 3 | S | 120x120 | 1 | PASSED | [FILL] | [FILL] | 1.00 | 1.00 | Baseline check |
| 2026-12-12 | Member 2 | S | 120x120 | 4 | PASSED | [FILL] | [FILL] | [FILL] | [FILL] | Max err < 1e-11 |
| 2026-12-12 | Member 2 | M | 480x480 | 4 | PASSED | [FILL] | [FILL] | [FILL] | [FILL] | 6h run scaled x8 |
| 2026-12-12 | Member 3 | L | 1200x1200 | 4 | PASSED | [FILL] | [FILL] | [FILL] | [FILL] | 1h run scaled x48 |
| 2026-12-12 | Member 3 | XL | 2400x2400 | 4 | PASSED | [FILL] | [FILL] | [FILL] | [FILL] | 1h run scaled x48 |
