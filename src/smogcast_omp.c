#include "smog_common.h"
#include <omp.h>

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a, db = *(const double *)b;
    return (da > db) - (da < db);
}

void run_omp_sim(int n, int M, int sim_hours, int nthreads, FILE *out_fp,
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
        #pragma omp parallel for num_threads(nthreads) default(none) shared(total_cells, C, C_new)
        for (size_t idx = 0; idx < total_cells; idx++) {
            C[idx] = CBG;
            C_new[idx] = CBG;
        }
        memset(peak, 0, int_cells * sizeof(double));

        for (int h = 0; h < sim_hours; h++) {
            double t0 = omp_get_wtime();
            double u, v;
            wind(m, h, &u, &v);
            #pragma omp parallel for num_threads(nthreads) default(none) shared(S, n, w, g, h)
            for (int j = 1; j <= n; j++) {
                for (int i = 1; i <= n; i++) {
                    S[(size_t)j * w + i] = emission((i - 0.5) * g.dx, (j - 0.5) * g.dx, h);
                }
            }
            set_ghosts(C, n, n, 1, 1, h);
            set_ghosts(C_new, n, n, 1, 1, h);
            *t_host += omp_get_wtime() - t0;

            t0 = omp_get_wtime();
            for (int step = 0; step < g.steps_per_hour; step++) {
                #pragma omp parallel for num_threads(nthreads) default(none) schedule(static) \
                    shared(n, w, C, C_new, S, u, v, inv_dx, inv_dx2, dt)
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
            double dsum[NDIST] = {0.0}, dmax[NDIST] = {0.0}, expo = 0.0;
            long exc0 = 0, exc1 = 0, b0 = 0, b1 = 0;

            #pragma omp parallel for num_threads(nthreads) default(none) \
                shared(n, w, C, peak, g) \
                reduction(+: dsum[:NDIST], expo, exc0, exc1, b0, b1) \
                reduction(max: dmax[:NDIST])
            for (int j = 1; j <= n; j++) {
                for (int i = 1; i <= n; i++) {
                    double c = C[(size_t)j * w + i];
                    int d = district(i, j, n);
                    dsum[d] += c;
                    if (c > dmax[d]) dmax[d] = c;
                    expo += population((i - 0.5) * g.dx, (j - 0.5) * g.dx) * c;
                    exc0 += (c > TAU1);
                    exc1 += (c > TAU2);
                    b0   += (fabs(c - TAU1) < BAND);
                    b1   += (fabs(c - TAU2) < BAND);

                    size_t pidx = (size_t)(j - 1) * n + (i - 1);
                    if (c > peak[pidx]) peak[pidx] = c;
                }
            }
            Stats st;
            for (int d = 0; d < NDIST; d++) { st.dsum[d] = dsum[d]; st.dmax[d] = dmax[d]; }
            st.expo = expo; st.exc[0] = exc0; st.exc[1] = exc1; st.border[0] = b0; st.border[1] = b1;
            if (out_fp) write_stats(out_fp, m, h + 1, &st, n, g.dx);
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
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <threads> <n> <M> [outfile] [reps] [hours]\n", argv[0]);
        return 1;
    }
    int nthreads = atoi(argv[1]);
    int n = atoi(argv[2]);
    int M = atoi(argv[3]);
    const char *outfile = (argc >= 5 && strcmp(argv[4], "-") != 0) ? argv[4] : NULL;
    int reps = (argc >= 6) ? atoi(argv[5]) : 1;
    int hours = (argc >= 7) ? atoi(argv[6]) : HOURS;

    double *t_tot = malloc(reps * sizeof(double));
    double best_tot = 1e30, best_sten = 0, best_host = 0, best_stat = 0;

    for (int r = 0; r < reps; r++) {
        FILE *fp = (r == 0 && outfile) ? fopen(outfile, "w") : NULL;
        double ts, th, tst;
        double t0 = omp_get_wtime();
        run_omp_sim(n, M, hours, nthreads, fp, &ts, &th, &tst);
        double dt = omp_get_wtime() - t0;
        if (fp) fclose(fp);

        t_tot[r] = dt;
        if (dt < best_tot) {
            best_tot = dt; best_sten = ts; best_host = th; best_stat = tst;
        }
    }

    qsort(t_tot, reps, sizeof(double), cmp_double);
    double med_tot = t_tot[reps / 2];

    printf("OMP p=%d n=%d M=%d hours=%d reps=%d | min=%.6f s median=%.6f s | stencil=%.6f s host=%.6f s stats=%.6f s\n",
           nthreads, n, M, hours, reps, best_tot, med_tot, best_sten, best_host, best_stat);
    printf("CSV_OMP,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f\n",
           nthreads, n, M, hours, best_tot, med_tot, best_sten, best_host, best_stat);

    free(t_tot);
    return 0;
}
