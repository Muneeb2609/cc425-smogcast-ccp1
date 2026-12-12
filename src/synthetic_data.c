#include "smogcast.h"

SimConfig get_tier_config(char tier, int custom_hours) {
    SimConfig cfg;
    cfg.tier = tier;
    switch (tier) {
        case 'S': cfg.nx = 120;  cfg.ny = 120;  cfg.dx = 1000.0; break;
        case 'M': cfg.nx = 480;  cfg.ny = 480;  cfg.dx = 250.0;  break;
        case 'L': cfg.nx = 1200; cfg.ny = 1200; cfg.dx = 100.0;  break;
        case 'X': cfg.nx = 2400; cfg.ny = 2400; cfg.dx = 50.0;   break;
        default:
            fprintf(stderr, "Unknown tier '%c'. Use S, M, L, or X (XL).\n", tier);
            exit(1);
    }
    double dt_max = 0.9 / ((2.0 * MAX_WIND) / cfg.dx + (4.0 * DIFFUSION_K) / (cfg.dx * cfg.dx));
    cfg.steps_per_hour = (int)ceil(3600.0 / dt_max);
    cfg.dt = 3600.0 / cfg.steps_per_hour;
    int hours = (custom_hours > 0) ? custom_hours : 48;
    cfg.total_steps = cfg.steps_per_hour * hours;
    return cfg;
}

void init_synthetic_fields(const SimConfig *cfg, int member_id,
                           double *C0, double *u, double *v,
                           double *S, int *district_mask, double *pop_grid) {
    int W = cfg->nx + 2;
    int H = cfg->ny + 2;
    double perturb = 1.0 + 0.02 * (member_id - 16);

    for (int i = 0; i < H; i++) {
        for (int j = 0; j < W; j++) {
            size_t idx = (size_t)i * W + j;
            double x_km = (j - 0.5) * (cfg->dx / 1000.0);
            double y_km = (i - 0.5) * (cfg->dx / 1000.0);

            C0[idx] = 85.0;
            if (j >= cfg->nx) C0[idx] = 320.0 * perturb;

            u[idx] = -2.1 * perturb;
            v[idx] = -0.8 * perturb;

            double dist2 = (x_km - 60.0)*(x_km - 60.0) + (y_km - 60.0)*(y_km - 60.0);
            S[idx] = (dist2 < 225.0) ? 0.045 : 0.005;
            if (x_km > 105.0) S[idx] += 0.08 * perturb;

            int di = (i * 3) / H; if (di > 2) di = 2;
            int dj = (j * 3) / W; if (dj > 2) dj = 2;
            district_mask[idx] = di * 3 + dj;

            pop_grid[idx] = (dist2 < 400.0) ? 15000.0 : 2000.0;
        }
    }
}

void compute_hourly_stats(const SimConfig *cfg, const double *C,
                          const int *district_mask, const double *pop_grid,
                          HourlyStats *stats) {
    int W = cfg->nx + 2;
    double d_sum[NUM_DISTRICTS] = {0.0};
    long d_cnt[NUM_DISTRICTS] = {0};
    for (int d = 0; d < NUM_DISTRICTS; d++) stats->district_max[d] = 0.0;
    for (int k = 0; k < TOP_K_HOTSPOTS; k++) stats->top20_vals[k] = 0.0;

    double total_pop_exp = 0.0, total_pop = 0.0;
    long c150 = 0, c250 = 0;

    for (int i = 1; i <= cfg->ny; i++) {
        for (int j = 1; j <= cfg->nx; j++) {
            size_t idx = (size_t)i * W + j;
            double val = C[idx];
            int d = district_mask[idx];

            d_sum[d] += val;
            d_cnt[d]++;
            if (val > stats->district_max[d]) stats->district_max[d] = val;

            total_pop_exp += val * pop_grid[idx];
            total_pop += pop_grid[idx];
            if (val > THRESH_1) c150++;
            if (val > THRESH_2) c250++;

            if (val > stats->top20_vals[TOP_K_HOTSPOTS - 1]) {
                int pos = TOP_K_HOTSPOTS - 1;
                while (pos > 0 && val > stats->top20_vals[pos - 1]) {
                    stats->top20_vals[pos] = stats->top20_vals[pos - 1];
                    pos--;
                }
                stats->top20_vals[pos] = val;
            }
        }
    }
    for (int d = 0; d < NUM_DISTRICTS; d++) {
        stats->district_mean[d] = (d_cnt[d] > 0) ? (d_sum[d] / d_cnt[d]) : 0.0;
    }
    stats->pop_weighted_exposure = (total_pop > 0.0) ? (total_pop_exp / total_pop) : 0.0;
    stats->count_above_150 = c150;
    stats->count_above_250 = c250;
}
