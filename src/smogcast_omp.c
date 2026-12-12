#include "smogcast.h"
#include <omp.h>

void compute_hourly_stats_omp(const SimConfig *cfg, const double *C,
                              const int *district_mask, const double *pop_grid,
                              HourlyStats *stats, int nthreads) {
    int W = cfg->nx + 2;
    int nx = cfg->nx, ny = cfg->ny;
    double d_sum[NUM_DISTRICTS] = {0.0};
    long d_cnt[NUM_DISTRICTS] = {0};
    double d_max[NUM_DISTRICTS] = {0.0};
    double total_pop_exp = 0.0, total_pop = 0.0;
    long c150 = 0, c250 = 0;

    #pragma omp parallel for num_threads(nthreads) default(none) \
        shared(W, nx, ny, C, district_mask, pop_grid) \
        reduction(+: d_sum[:NUM_DISTRICTS], d_cnt[:NUM_DISTRICTS], total_pop_exp, total_pop, c150, c250) \
        reduction(max: d_max[:NUM_DISTRICTS])
    for (int i = 1; i <= ny; i++) {
        for (int j = 1; j <= nx; j++) {
            size_t idx = (size_t)i * W + j;
            double val = C[idx];
            int d = district_mask[idx];
            d_sum[d] += val;
            d_cnt[d]++;
            if (val > d_max[d]) d_max[d] = val;
            total_pop_exp += val * pop_grid[idx];
            total_pop += pop_grid[idx];
            if (val > THRESH_1) c150++;
            if (val > THRESH_2) c250++;
        }
    }

    for (int d = 0; d < NUM_DISTRICTS; d++) {
        stats->district_mean[d] = (d_cnt[d] > 0) ? (d_sum[d] / d_cnt[d]) : 0.0;
        stats->district_max[d]  = d_max[d];
    }
    stats->pop_weighted_exposure = (total_pop > 0.0) ? (total_pop_exp / total_pop) : 0.0;
    stats->count_above_150 = c150;
    stats->count_above_250 = c250;
}

void run_omp_member(const SimConfig *cfg, double *C, double *C_new,
                    const double *u, const double *v, const double *S,
                    const int *district_mask, const double *pop_grid,
                    HourlyStats *final_stats, int nthreads) {
    int W = cfg->nx + 2;
    int nx = cfg->nx, ny = cfg->ny;
    double inv_dx = 1.0 / cfg->dx;
    double inv_dx2 = inv_dx * inv_dx;
    double dt = cfg->dt;

    for (int step = 1; step <= cfg->total_steps; step++) {
        for (int i = 1; i <= ny; i++) {
            C[i * W + 0]      = C[i * W + 1];
            C[i * W + nx + 1] = C[i * W + nx];
        }
        for (int j = 1; j <= nx; j++) {
            C[0 * W + j]        = C[1 * W + j];
            C[(ny + 1) * W + j] = C[ny * W + j];
        }

        #pragma omp parallel for num_threads(nthreads) default(none) schedule(static) \
            shared(W, nx, ny, C, C_new, u, v, S, inv_dx, inv_dx2, dt)
        for (int i = 1; i <= ny; i++) {
            for (int j = 1; j <= nx; j++) {
                size_t idx = (size_t)i * W + j;
                double c_c = C[idx];
                double c_e = C[idx + 1];
                double c_w = C[idx - 1];
                double c_n = C[idx + W];
                double c_s = C[idx - W];

                double u_ij = u[idx];
                double v_ij = v[idx];
                double adv_x = (u_ij > 0.0) ? u_ij * (c_c - c_w) * inv_dx
                                            : u_ij * (c_e - c_c) * inv_dx;
                double adv_y = (v_ij > 0.0) ? v_ij * (c_c - c_s) * inv_dx
                                            : v_ij * (c_n - c_c) * inv_dx;

                double diff = DIFFUSION_K * (c_e + c_w + c_n + c_s - 4.0 * c_c) * inv_dx2;
                C_new[idx] = c_c + dt * (diff - (adv_x + adv_y) - DECAY_LAMBDA * c_c + S[idx]);
            }
        }

        double *tmp = C; C = C_new; C_new = tmp;

        if (step % cfg->steps_per_hour == 0) {
            compute_hourly_stats_omp(cfg, C, district_mask, pop_grid, final_stats, nthreads);
        }
    }
}

void run_serial_ref(const SimConfig *cfg, double *C, double *C_new,
                    const double *u, const double *v, const double *S,
                    const int *district_mask, const double *pop_grid,
                    HourlyStats *final_stats) {
    int W = cfg->nx + 2;
    double inv_dx = 1.0 / cfg->dx, inv_dx2 = inv_dx * inv_dx, dt = cfg->dt;
    for (int step = 1; step <= cfg->total_steps; step++) {
        for (int i = 1; i <= cfg->ny; i++) {
            C[i * W + 0] = C[i * W + 1];
            C[i * W + cfg->nx + 1] = C[i * W + cfg->nx];
        }
        for (int j = 1; j <= cfg->nx; j++) {
            C[0 * W + j] = C[1 * W + j];
            C[(cfg->ny + 1) * W + j] = C[cfg->ny * W + j];
        }
        for (int i = 1; i <= cfg->ny; i++) {
            for (int j = 1; j <= cfg->nx; j++) {
                size_t idx = (size_t)i * W + j;
                double c_c = C[idx], c_e = C[idx+1], c_w = C[idx-1], c_n = C[idx+W], c_s = C[idx-W];
                double adv_x = (u[idx] > 0.0) ? u[idx]*(c_c - c_w)*inv_dx : u[idx]*(c_e - c_c)*inv_dx;
                double adv_y = (v[idx] > 0.0) ? v[idx]*(c_c - c_s)*inv_dx : v[idx]*(c_n - c_c)*inv_dx;
                double diff = DIFFUSION_K * (c_e + c_w + c_n + c_s - 4.0 * c_c) * inv_dx2;
                C_new[idx] = c_c + dt * (diff - (adv_x + adv_y) - DECAY_LAMBDA * c_c + S[idx]);
            }
        }
        double *tmp = C; C = C_new; C_new = tmp;
        if (step % cfg->steps_per_hour == 0)
            compute_hourly_stats(cfg, C, district_mask, pop_grid, final_stats);
    }
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <threads> <tier: S|M|L|X> <hours: 1..48> [reps]\n", argv[0]);
        return 1;
    }
    int nthreads = atoi(argv[1]);
    char tier    = argv[2][0];
    int hours    = atoi(argv[3]);
    int reps     = (argc >= 5) ? atoi(argv[4]) : 3;

    SimConfig cfg = get_tier_config(tier, hours);
    size_t cells = (size_t)(cfg.nx + 2) * (cfg.ny + 2);

    double *C0 = malloc(cells * sizeof(double));
    double *Cs = malloc(cells * sizeof(double)), *Csn = malloc(cells * sizeof(double));
    double *Cp = malloc(cells * sizeof(double)), *Cpn = malloc(cells * sizeof(double));
    double *u  = malloc(cells * sizeof(double)), *v   = malloc(cells * sizeof(double));
    double *S  = malloc(cells * sizeof(double));
    int    *dm = malloc(cells * sizeof(int));
    double *pg = malloc(cells * sizeof(double));

    init_synthetic_fields(&cfg, 0, C0, u, v, S, dm, pg);

    HourlyStats st_s, st_p;
    memcpy(Cs, C0, cells * sizeof(double));
    memcpy(Csn, C0, cells * sizeof(double));
    double t0 = omp_get_wtime();
    run_serial_ref(&cfg, Cs, Csn, u, v, S, dm, pg, &st_s);
    double t_serial = omp_get_wtime() - t0;

    double t_par = 1e30;
    for (int r = 0; r < reps; r++) {
        memcpy(Cp, C0, cells * sizeof(double));
        memcpy(Cpn, C0, cells * sizeof(double));
        t0 = omp_get_wtime();
        run_omp_member(&cfg, Cp, Cpn, u, v, S, dm, pg, &st_p, nthreads);
        double dt = omp_get_wtime() - t0;
        if (dt < t_par) t_par = dt;
    }

    double max_err = 0.0;
    for (size_t k = 0; k < cells; k++) {
        double err = fabs(Cs[k] - Cp[k]);
        if (err > max_err) max_err = err;
    }
    int passed = (max_err < 1e-11 && st_s.count_above_150 == st_p.count_above_150);
    double speedup = t_serial / t_par;
    double eff = speedup / nthreads;
    double karp_flatt = (nthreads > 1) ? ((1.0 / speedup - 1.0 / nthreads) / (1.0 - 1.0 / nthreads)) : 0.0;

    printf("Tier %c (%dx%d) | threads=%d | hours=%d | steps=%d\n",
           cfg.tier, cfg.nx, cfg.ny, nthreads, hours, cfg.total_steps);
    printf("verification: %s (max_err = %.3e, c150_s=%ld, c150_p=%ld)\n",
           passed ? "PASSED" : "FAILED", max_err, st_s.count_above_150, st_p.count_above_150);
    printf("T_serial = %.6f s | T_omp = %.6f s | Speedup = %.2fx | Eff = %.2f | Karp-Flatt e = %.4f\n",
           t_serial, t_par, speedup, eff, karp_flatt);
    printf("CSV_OMP,%c,%d,%d,%.6f,%.6f,%.3f,%.3f,%.4f\n",
           cfg.tier, nthreads, cfg.nx, t_serial, t_par, speedup, eff, karp_flatt);

    free(C0); free(Cs); free(Csn); free(Cp); free(Cpn);
    free(u); free(v); free(S); free(dm); free(pg);
    return passed ? 0 : 2;
}
