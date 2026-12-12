#include "smogcast.h"
#include <omp.h>

void run_serial_member(const SimConfig *cfg, double *C, double *C_new,
                       const double *u, const double *v, const double *S,
                       const int *district_mask, const double *pop_grid,
                       HourlyStats *final_stats) {
    int W = cfg->nx + 2;
    double inv_dx = 1.0 / cfg->dx;
    double inv_dx2 = inv_dx * inv_dx;
    double dt = cfg->dt;

    for (int step = 1; step <= cfg->total_steps; step++) {
        for (int i = 1; i <= cfg->ny; i++) {
            C[i * W + 0]           = C[i * W + 1];
            C[i * W + cfg->nx + 1] = C[i * W + cfg->nx];
        }
        for (int j = 1; j <= cfg->nx; j++) {
            C[0 * W + j]             = C[1 * W + j];
            C[(cfg->ny + 1) * W + j] = C[cfg->ny * W + j];
        }

        for (int i = 1; i <= cfg->ny; i++) {
            for (int j = 1; j <= cfg->nx; j++) {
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
            compute_hourly_stats(cfg, C, district_mask, pop_grid, final_stats);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <tier: S|M|L|X> <hours: 1..48> [reps]\n", argv[0]);
        return 1;
    }
    char tier = argv[1][0];
    int hours = atoi(argv[2]);
    int reps  = (argc >= 4) ? atoi(argv[3]) : 3;

    SimConfig cfg = get_tier_config(tier, hours);
    size_t cells = (size_t)(cfg.nx + 2) * (cfg.ny + 2);

    double *C0 = malloc(cells * sizeof(double));
    double *C  = malloc(cells * sizeof(double));
    double *Cn = malloc(cells * sizeof(double));
    double *u  = malloc(cells * sizeof(double));
    double *v  = malloc(cells * sizeof(double));
    double *S  = malloc(cells * sizeof(double));
    int    *dm = malloc(cells * sizeof(int));
    double *pg = malloc(cells * sizeof(double));

    init_synthetic_fields(&cfg, 0, C0, u, v, S, dm, pg);

    HourlyStats stats;
    double best_t = 1e30;
    for (int r = 0; r < reps; r++) {
        memcpy(C, C0, cells * sizeof(double));
        memcpy(Cn, C0, cells * sizeof(double));
        double t0 = omp_get_wtime();
        run_serial_member(&cfg, C, Cn, u, v, S, dm, pg, &stats);
        double dt = omp_get_wtime() - t0;
        if (dt < best_t) best_t = dt;
    }

    double total_updates = (double)cfg.nx * cfg.ny * cfg.total_steps;
    double gbps = (total_updates * 64.0) / best_t / 1e9;
    double proj_48h_16m = best_t * (48.0 / hours) * 16.0;

    printf("Tier %c (%dx%d), hours=%d, steps=%d, reps=%d\n",
           cfg.tier, cfg.nx, cfg.ny, hours, cfg.total_steps, reps);
    printf("Best T_serial = %.6f s | Bandwidth = %.2f GB/s | PopExposure = %.2f ug/m3\n",
           best_t, gbps, stats.pop_weighted_exposure);
    printf("Projected 48h x 16 members (Serial) = %.2f s (%.2f min)\n",
           proj_48h_16m, proj_48h_16m / 60.0);
    printf("CSV_SERIAL,%c,%d,%d,%.6f,%.2f,%.2f\n",
           cfg.tier, cfg.nx, cfg.total_steps, best_t, gbps, proj_48h_16m);

    free(C0); free(C); free(Cn); free(u); free(v); free(S); free(dm); free(pg);
    return 0;
}
