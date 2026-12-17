#include "smog_common.h"
#include <omp.h>

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a, db = *(const double *)b;
    return (da > db) - (da < db);
}

void run_serial_sim(int n, int M, int sim_hours, FILE *out_fp,
                    double *t_stencil, double *t_host, double *t_stats) {
    Grid g = make_grid(n);
    int w = n + 2;
    size_t total_cells = (size_t)w * w;
    size_t int_cells = (size_t)n * n;

    double *C     = malloc(total_cells * sizeof(double));
    double *C_new = malloc(total_cells * sizeof(double));
    double *S     = malloc(total_cells * sizeof(double));
    double *peak  = malloc(int_cells * sizeof(double));
    int    *exc_map = calloc(int_cells, sizeof(int));

    *t_stencil = 0.0; *t_host = 0.0; *t_stats = 0.0;
    double inv_dx = 1.0 / g.dx;
    double inv_dx2 = inv_dx * inv_dx;
    double dt = g.dt;

    for (int m = 0; m < M; m++) {
        for (size_t idx = 0; idx < total_cells; idx++) {
            C[idx] = CBG;
            C_new[idx] = CBG;
        }
        memset(peak, 0, int_cells * sizeof(double));

        for (int h = 0; h < sim_hours; h++) {
            double t0 = omp_get_wtime();
            double u, v;
            wind(m, h, &u, &v);
            fill_source(S, n, n, 1, g.dx, h);
            set_ghosts(C, n, n, 1, 1, h);
            set_ghosts(C_new, n, n, 1, 1, h);
            *t_host += omp_get_wtime() - t0;

            t0 = omp_get_wtime();
            for (int step = 0; step < g.steps_per_hour; step++) {
                for (int j = 1; j <= n; j++) {
                    for (int i = 1; i <= n; i++) {
                        size_t idx = (size_t)j * w + i;
                        double c_c = C[idx];
                        double c_e = C[idx + 1];
                        double c_w = C[idx - 1];
                        double c_n = C[idx + w];
                        double c_s = C[idx - w];

                        double D  = KDIFF * (c_e + c_w + c_n + c_s - 4.0 * c_c) * inv_dx2;
                        double Ax = (u > 0.0) ? u * (c_c - c_w) * inv_dx : u * (c_e - c_c) * inv_dx;
                        double Ay = (v > 0.0) ? v * (c_c - c_s) * inv_dx : v * (c_n - c_c) * inv_dx;
                        C_new[idx] = c_c + dt * (D - Ax - Ay - LAMBDA * c_c + S[idx]);
                    }
                }
                double *tmp = C; C = C_new; C_new = tmp;
            }
            *t_stencil += omp_get_wtime() - t0;

            t0 = omp_get_wtime();
            Stats st;
            stats_zero(&st);
            accum_stats(C, n, n, 1, g.dx, &st);
            if (out_fp) write_stats(out_fp, m, h + 1, &st, n, g.dx);

            for (int j = 1; j <= n; j++) {
                for (int i = 1; i <= n; i++) {
                    double val = C[(size_t)j * w + i];
                    size_t pidx = (size_t)(j - 1) * n + (i - 1);
                    if (val > peak[pidx]) peak[pidx] = val;
                }
            }
            *t_stats += omp_get_wtime() - t0;
        }

        for (size_t pidx = 0; pidx < int_cells; pidx++) {
            if (peak[pidx] > TAU2) exc_map[pidx]++;
        }
    }

    long prob_sum = 0;
    for (size_t pidx = 0; pidx < int_cells; pidx++) prob_sum += exc_map[pidx];
    if (out_fp) fprintf(out_fp, "# prob_sum %ld\n", prob_sum);

    free(C); free(C_new); free(S); free(peak); free(exc_map);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <n> <M> [outfile] [reps] [hours]\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    int M = atoi(argv[2]);
    const char *outfile = (argc >= 4 && strcmp(argv[3], "-") != 0) ? argv[3] : NULL;
    int reps = (argc >= 5) ? atoi(argv[4]) : 1;
    int hours = (argc >= 6) ? atoi(argv[5]) : HOURS;

    double *t_tot = malloc(reps * sizeof(double));
    double best_tot = 1e30, best_sten = 0, best_host = 0, best_stat = 0;

    for (int r = 0; r < reps; r++) {
        FILE *fp = (r == 0 && outfile) ? fopen(outfile, "w") : NULL;
        double ts, th, tst;
        double t0 = omp_get_wtime();
        run_serial_sim(n, M, hours, fp, &ts, &th, &tst);
        double dt = omp_get_wtime() - t0;
        if (fp) fclose(fp);

        t_tot[r] = dt;
        if (dt < best_tot) {
            best_tot = dt; best_sten = ts; best_host = th; best_stat = tst;
        }
    }

    qsort(t_tot, reps, sizeof(double), cmp_double);
    double med_tot = t_tot[reps / 2];

    Grid g = make_grid(n);
    double updates = (double)n * n * g.steps_per_hour * hours * M;
    double bw_gbps = (updates * 64.0) / best_sten / 1e9;

    printf("SERIAL n=%d M=%d hours=%d reps=%d | min=%.6f s median=%.6f s | stencil=%.6f s host=%.6f s stats=%.6f s | Stencil_BW=%.2f GB/s\n",
           n, M, hours, reps, best_tot, med_tot, best_sten, best_host, best_stat, bw_gbps);
    printf("CSV_SER,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.2f\n",
           n, M, hours, reps, best_tot, med_tot, best_sten, best_host, best_stat, bw_gbps);

    free(t_tot);
    return 0;
}
