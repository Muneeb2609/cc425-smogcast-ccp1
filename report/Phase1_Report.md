# CC425 Parallel & Distributed Computing — CCP-1 (SmogCast) Phase 1 Report

## A1.1 Problem Formulation (Owner: Member 1)
### Stakeholder Conflict Matrix
1. **Air-Quality Cell (Client):** Requires a defensible 48-hour forecast with quantified uncertainty by 8:00 PM vs. finite compute budget.
2. **School Education Dept:** Needs binary district closure decisions by 8:00 PM; false positives waste school days, conflicting with **Health Dept/Hospitals** who demand early warnings near clinics/schools at <= 100 m resolution.
3. **Citizens:** Need clear 1 km probability maps without false all-clears vs. officials wanting a single deterministic metric.
4. **Industry / Brick Kilns / Traffic Police:** Oppose precautionary shutdowns unless exceedance probability is statistically justified.
5. **University Computing Center:** Enforces a strict node-hour fair-share cap and restricts GPU access to **30 minutes** of the 60-minute window.

### Measurable Acceptance Criteria (R1–R7)
- **R1 (Timeliness):** Total wall-clock time T_total = T_IO + T_compute + T_post <= 3600 s (60 min) starting at 6:00 PM.
- **R2 (Spatial Resolution):** dx = 100 m (Tier L) near schools and urban core; dx = 250 m (Tier M) acceptable for regional district means.
- **R3 (Uncertainty Quantification):** Ensemble size M >= 16 perturbed wind members to estimate P(C > 150 ug/m3) and P(C > 250 ug/m3).
- **R4 (Numerical Correctness):** Parallel field matches serial baseline within max |C_par - C_ser| < 1e-11, with exact integer match on threshold cell counts.
- **R5 (Scalability & Portability):** Must scale across shared-memory (OpenMP), distributed-memory (MPI), and GPU (CUDA) architectures without platform lock-in.
- **R6 (Resource Cap):** GPU execution time T_CUDA <= 1800 s (30 min) per nightly run; CPU runs stay within fair-share node-hour limits.
- **R7 (Reproducibility & Auditability):** Deterministic seed control per ensemble member and bit-reproducible hourly district summaries.

### Justified Assumptions & Trade-Off Space
- **Ensemble Size (M=16 vs. 32):** Standard error scales as 1/sqrt(M); doubling M from 16 to 32 doubles compute cost (2x) for only a 29% reduction in sampling error, violating R1/R6 at fine grids.
- **Threshold Boundary Rounding (R4):** Cells within +/- 0.01 ug/m3 of 150 or 250 ug/m3 are flagged as borderline so floating-point reassociation cannot silently flip district closure calls.
- **Resolution vs. Ensemble Trade-Off:** Fine grids (Tier L/XL) reduce numerical diffusion errors near schools (R2) but increase cell updates by (dx_coarse / dx_fine)^3 because explicit CFL stability halves dt whenever dx halves. Running Tier L (100 m) over the 40x40 km Lahore urban core nested inside Tier M (250 m) for rural districts cuts cell updates by ~70% while preserving school-level hotspot fidelity.

## A1.2 Dependence Analysis & Foster's Decomposition Design (Owner: Member 2)
### Dependence Analysis
- **Spatial Loop-Carried Dependences:** Updating C[i][j] reads 4 cardinal neighbors. In-place updates create Flow (RAW) and Anti (WAR) dependences. Double buffering (`C` read-only, `C_new` write-only, pointer swap after barrier) removes all intra-step spatial dependences.
- **Temporal Dependence:** Step n+1 strictly depends on step n across all cells.
- **Reduction Dependences:** Hourly district stats accumulate across (i,j), resolved via race-free OpenMP reductions (`reduction(+: ...)` and `reduction(max: ...)`).

### Foster's Four-Step Methodology
1. **Partitioning:** Primitive tasks (e, i, j) for ensemble member e in [1, M] and grid cell (i,j).
2. **Communication:** 1-cell halo (4 neighbors) per timestep n, plus global hourly reductions for 9 districts and top-20 hotspots.
3. **Agglomeration:**
   - *OpenMP:* Contiguous row strips (`#pragma omp parallel for` over `i`) for spatial cache-line locality.
   - *MPI (Hypothesis):* 2D block decomposition minimizing perimeter-to-area halo traffic, or embarrassingly parallel ensemble distribution across ranks.
   - *CUDA (Hypothesis):* 2D thread blocks (16x16) loading 18x18 tiles (with 1-cell halo) into `__shared__` memory.
4. **Mapping:** `schedule(static)` across physical cores with `OMP_PROC_BIND=close` due to uniform per-cell work.

### Rejected Alternatives
- **In-place Gauss-Seidel update:** Rejected due to diagonal wavefront dependence that serializes row-parallel loops and alters numerical convergence.
- **`schedule(dynamic, 1)`:** Rejected because uniform grid work makes atomic queue overhead counterproductive.

## A1.3 Verified Serial Baseline & Methodology (Owner: Member 3)
### Platform & Compiler Specifications
[PASTE BENCHMARK MACHINE ./scripts/get_specs.sh OUTPUT HERE]

### Measurement Methodology
- **Timed Region:** Strictly the time-stepping compute loop and hourly reductions (excluding `malloc` and synthetic initialization).
- **Timer & Resolution:** Wall-clock `omp_get_wtime()` (~10^-7 s resolution).
- **Build Flags:** `gcc -O2 -Wall -fopenmp -lm`.
- **Repetitions:** Minimum of 3 repetitions reported to filter OS jitter.

### Verification Gate Summary
[PASTE VERIFICATION LINES FROM logs/tierS_p*.txt AND logs/tierM_p*.txt HERE]

## A1.4 Characterization, Bandwidth & Amdahl Modeling (Owner: Member 3)
### Work & Memory Characterization Table

| Tier | Grid | Steps (48h) | Cell Updates / Member | Measured T_serial (1 Member, 48h) | Projected Serial (16 Members, 48h) | Achieved Bandwidth (GB/s) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **S** | 120x120 | 1,200 | 1.73e7 | [FILL] | [FILL] | [FILL] |
| **M** | 480x480 | 5,232 | 1.21e9 | [FILL] | [FILL] | [FILL] |
| **L** | 1200x1200 | 15,360 | 2.21e10 | [FILL] | [FILL] | [FILL] |
| **XL** | 2400x2400 | 38,400 | 2.21e11 | [FILL] | [FILL] | [FILL] |

### Roofline, Amdahl & Karp-Flatt Analysis
- **Arithmetic Intensity:** ~18 FLOPs / 64 bytes = **0.28 FLOP/byte** (< 1), confirming SmogCast is **memory-bandwidth bound** on CPUs.
- **Amdahl Bound:** With measured serial fraction r ≈ 0.02, S_max(4) = 3.77x and S_max(8) = 7.02x.
- **Karp-Flatt Metric:** e = (1/S - 1/p)/(1 - 1/p) = `[FILL FROM CSV]`.
- **Falsifiable Predictions (48h, M=16):** `[FILL WITH YOUR PROJECTED MINUTES FOR OPENMP, MPI, AND CUDA]`
