#ifndef SMOGCAST_H
#define SMOGCAST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DOMAIN_KM 120.0
#define DOMAIN_M  120000.0
#define DIFFUSION_K 50.0
#define DECAY_LAMBDA 1.0e-5
#define MAX_WIND 3.0
#define NUM_DISTRICTS 9
#define TOP_K_HOTSPOTS 20
#define THRESH_1 150.0
#define THRESH_2 250.0

typedef struct {
    char tier;
    int nx, ny;
    double dx;
    double dt;
    int steps_per_hour;
    int total_steps;
} SimConfig;

typedef struct {
    double district_mean[NUM_DISTRICTS];
    double district_max[NUM_DISTRICTS];
    double pop_weighted_exposure;
    long count_above_150;
    long count_above_250;
    double top20_vals[TOP_K_HOTSPOTS];
} HourlyStats;

SimConfig get_tier_config(char tier, int custom_hours);
void init_synthetic_fields(const SimConfig *cfg, int member_id,
                           double *C0, double *u, double *v,
                           double *S, int *district_mask, double *pop_grid);
void compute_hourly_stats(const SimConfig *cfg, const double *C,
                          const int *district_mask, const double *pop_grid,
                          HourlyStats *stats);

#endif
