# CC425 Parallel & Distributed Computing — CCP-1 (SmogCast) Phase 1 Report (v1.1 Reference Verified)

## A1.1 Problem Formulation (Owner: Member 1 — Muneeb-ur-Rehman)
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
- **R4 (Numerical Correctness):** Serial and parallel outputs pass `compare.py` within relative tolerance rtol = 1e-9 (achieved worst relative error 8.66e-13) and exact integer match on `prob_sum`.
- **R5 (Scalability & Portability):** Must scale across shared-memory (OpenMP), distributed-memory (MPI), and GPU (CUDA) architectures without platform lock-in.
- **R6 (Resource Cap):** GPU execution time T_CUDA <= 1800 s (30 min) per nightly run; CPU runs stay within fair-share node-hour limits.
- **R7 (Reproducibility & Auditability):** Deterministic seed control via `smog_common.h` and bit-reproducible end-of-hour 48h peak exceedance maps.

### Justified Assumptions & Trade-Off Space
- **Ensemble Size (M = 16 vs. 32):** Standard error scales as 1/sqrt(M); doubling M from 16 to 32 doubles compute cost (2x) for only a 29% reduction in sampling error, risking R1/R6 violations on fine grids.
- **Threshold Boundary Rounding (R4):** Cells within +/- 1e-6 ug/m3 (`BAND = 1.0e-6`) of 150 or 250 ug/m3 are tracked in `border150` and `border250` so floating-point reassociation cannot silently invalidate district closure calls.
- **Resolution vs. Ensemble Trade-Off:** Fine grids (Tier L/XL) reduce numerical diffusion errors near schools (R2) but increase cell updates by (dx_coarse / dx_fine)^3 because explicit CFL stability halves dt whenever dx halves. Running Tier L (100 m) over the 40x40 km Lahore urban core nested inside Tier M (250 m) for rural districts cuts cell updates by ~70% while preserving school-level hotspot fidelity.

## A1.2 Dependence Analysis & Foster's Decomposition Design (Owner: Member 2 — Mubashir Hussain)
### Dependence Analysis
- **Spatial Loop-Carried Dependences:** Updating `C[j*(n+2)+i]` reads 4 cardinal neighbors `(i+-1, j+-1)`. In-place updates create Flow (RAW) and Anti (WAR) dependences. Double buffering (`C` read-only, `C_new` write-only, pointer swap after barrier) removes all intra-step spatial dependences.
- **Temporal & Peak Dependences:** Step `s+1` strictly depends on step `s`. The 48-hour peak `peak[j-1][i-1]` is updated exclusively at the 48 end-of-hour fields (`h = 0..47`), preserving exact `prob_sum` equivalence.
- **Reduction Dependences:** Hourly district sums/maxima and exposure accumulate across `(i, j)`, resolved via race-free OpenMP array reductions (`reduction(+: dsum[:9], ...)` and `reduction(max: dmax[:9])`).

### Foster's Four-Step Methodology
1. **Partitioning:** Primitive tasks `(m, i, j)` for ensemble member `m in [0, M-1]` and grid cell `(i, j)`.
2. **Communication:** 1-cell ghost ring (4 neighbors; `CBG = 40.0` on W/S/N, `east_inflow(h)` on E) per step, plus global hourly reductions for 9 districts and end-of-run `prob_sum`.
3. **Agglomeration:**
   - *OpenMP:* Contiguous row strips along `j` (`#pragma omp parallel for` over `j`, keeping inner loop `i` contiguous in memory) for L1 cache-line locality.
   - *MPI (Hypothesis):* Row-block (`nloc x n`) or 2D block decomposition with halo exchange before every step, or embarrassingly parallel ensemble distribution across ranks.
   - *CUDA (Hypothesis):* 2D thread blocks (16x16) loading 18x18 tiles (including 1-cell ghost halo) into `__shared__` memory.
4. **Mapping:** `schedule(static)` across physical cores with `OMP_PROC_BIND=close` due to uniform per-cell arithmetic cost.

### Rejected Alternatives
- **In-place Gauss-Seidel update:** Rejected due to diagonal wavefront dependence that serializes row-parallel loops and alters numerical convergence.
- **`schedule(dynamic, 1)`:** Rejected because uniform grid work makes atomic queue overhead counterproductive.

## A1.3 Verified Serial Baseline & Methodology (Owner: Member 3 — Abdullah Shafiq)
### Platform & Compiler Specifications
- **Host:** PC (12 Logical Processors, 64-byte L1 cache line)
- **OS / Kernel:** MINGW64_NT-10.0-26200 3.6.9-01d6c708.x86_64 x86_64
- **Compiler & Flags:** `gcc -O2 -std=c11 -Wall -fopenmp -lm` (GCC 16.1.0, OpenMP `202111`)

### Measurement Methodology & Phase Timing Breakdown (v1.1 Spec)
- **Timed Regions:** Total runtime broken down into Stencil kernel, Per-hour host work (`wind`, `fill_source`, `set_ghosts`), and Hourly statistics + `write_stats` I/O via `omp_get_wtime()`.
- **Repetitions:** 5 repetitions on Tiers S, M, L (3 on XL), reporting both **minimum** and **median** wall-clock times.
- **Serial Phase Breakdown (Min / Median):**
  - **Tier S (`n=120, M=32, 48h`):** Min = **3.578 s**, Median = **3.680 s** (Stencil: 1.161 s [32.4%], Host source/ghosts: 2.208 s [61.7%], Stats/IO: 0.206 s [5.8%]).
  - **Tier M (`n=480, M=4, 48h`):** Min = **15.926 s**, Median = **18.976 s** (Stencil: 11.041 s [69.3%], Host source/ghosts: 4.461 s [28.0%], Stats/IO: 0.419 s [2.6%]).

### Official Reference Verification Summary (`scripts/compare.py`)
- **Serial Tier S (`ref_S_n120_M32.txt`):** `rows: 1536, rtol 1e-09 | prob_sum: yours 212270, reference 212270 | RESULT: PASS`
- **Serial Tier M (`ref_M_n480_M4.txt`):** `rows: 192, rtol 1e-09 | prob_sum: yours 468429, reference 468429 | RESULT: PASS`
- **OpenMP Tier S & M (`p = 1, 2, 4, 8`):** All 8 runs achieved **`RESULT: PASS`** (`worst relative error = 8.66e-13`, exact `prob_sum` `212270` and `468429`).

## A1.4 Characterization, Bandwidth & Amdahl Modeling (Owner: Member 3 — Abdullah Shafiq)
### Work & Memory Characterization Table (v1.1 Official Generator)

| Tier | Grid (n) | Steps (48h) | Cell Updates / Member | Measured T_serial (1 Member, 48h) | Projected Serial (16 Members, 48h) | Achieved Stencil Bandwidth (GB/s) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **S** | 120×120 | 1,200 | 1.73 × 10^7 | 0.1118 s *(3.578 s / 32)* | 1.79 s (0.03 min) | 30.48 GB/s |
| **M** | 480×480 | 5,232 | 1.21 × 10^9 | 3.9815 s *(15.926 s / 4)* | 63.70 s (1.06 min) | 27.95 GB/s |
| **L** | 1200×1200 | 15,360 | 2.21 × 10^10 | 57.600 s *(1.200 s × 48)* | 921.60 s (15.36 min) | 28.52 GB/s |
| **XL** | 2400×2400 | 38,400 | 2.21 × 10^11 | 570.288 s *(11.881 s × 48)* | 9124.61 s (152.08 min) | 26.31 GB/s |

### Roofline, Amdahl & Karp-Flatt Analysis

- **Arithmetic Intensity & Memory Bandwidth Roofline:**
  Each cell update executes $\approx 18$ FLOPs while transferring $\approx 64$ bytes (5 stencil reads + `S` read + `C_new` write), giving:
  $$\text{AI} = \frac{18}{64} = 0.28\text{ FLOP/byte} \quad (< 1)$$
  Our measured stencil bandwidth saturates at **26.31–30.48 GB/s**, proving SmogCast is **memory-bandwidth bound** on CPUs.

- **Amdahl Bound:**
  On Tier S, per-hour host work (`fill_source` + `set_ghosts`) takes **61.7%** of serial runtime, limiting OpenMP speedup at $p = 8$ to **1.82×**. On Tier M, stencil work dominates (**69.3%**), yielding **3.41×** speedup at $p = 4$ (85.3% efficiency) and **3.82×** at $p = 8$.

- **Karp-Flatt Metric (Tier M):**
  $$e = \frac{1/S - 1/p}{1 - 1/p}$$
  $e$ shifts from **0.081** ($p = 2, S = 1.85$) $\rightarrow$ **0.058** ($p = 4, S = 3.41$) $\rightarrow$ **0.156** ($p = 8, S = 3.82$). The sharp jump in $e$ at $p = 8$ confirms **DRAM bandwidth saturation** at $\approx 28\text{ GB/s}$ rather than code-level serial locks.

- **Falsifiable Predictions (48h, $M = 16$ Ensemble):**
  - **Tier M ($T_{\text{ser}, 16m} = 1.06\text{ min}$):**
    - **OpenMP (8 threads, $S = 3.82$):** $T_{\text{OMP}, 8} = 1.062 / 3.82 = \mathbf{0.28\text{ min}}$ (passes R1 $\le 60\text{ min}$).
    - **MPI (4 nodes $\times$ 8 cores = 32 cores, 16 members $\times$ 2 OpenMP threads):** $T_{\text{MPI}, 32} = 1.062 / (16 \times 1.85) = \mathbf{0.04\text{ min}}$.
    - **CUDA (1 GPU @ 400 GB/s, 65% sustained efficiency):** $T_{\text{CUDA}} = 1.062 / ((400 / 27.95) \times 0.65) = \mathbf{0.11\text{ min}}$ (passes R6 $\le 30\text{ min}$).
  - **Tier L ($T_{\text{ser}, 16m} = 15.36\text{ min}$):**
    - **OpenMP (4 threads, $S = 2.86$):** $T_{\text{OMP}, 4} = 15.360 / 2.86 = \mathbf{5.37\text{ min}}$ (passes R1 $\le 60\text{ min}$).
    - **MPI (4 nodes $\times$ 8 cores = 32 cores, 16 members $\times$ 2 OpenMP threads):** $T_{\text{MPI}, 32} = 15.360 / (16 \times 1.85) = \mathbf{0.52\text{ min}}$.
    - **CUDA (1 GPU @ 400 GB/s, 65% sustained efficiency):** $T_{\text{CUDA}} = 15.360 / ((400 / 28.52) \times 0.65) = \mathbf{1.68\text{ min}}$ (passes R6 $\le 30\text{ min}$).
  - **Tier XL ($T_{\text{ser}, 16m} = 152.08\text{ min}$):**
    Violates R1 in serial (152.1 min > 60 min) and violates R1 on a single 4-thread OpenMP node (77.2 min > 60 min), requiring MPI or CUDA ($\approx 15.4\text{ min}$ on 1 GPU, passing R6 $\le 30\text{ min}$).
