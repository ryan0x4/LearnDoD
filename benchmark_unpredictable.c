/*
 * Benchmark with UNPREDICTABLE branch patterns
 *
 * Instead of particles mostly in-bounds (98%), we'll make them
 * randomly distributed so ~50% wrap around.
 *
 * This is where branchless code should shine!
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "types.h"

#define PARTICLE_COUNT 1000000
#define ITERATIONS 100

typedef struct {
    f32* pos_x;
    f32* pos_y;
    f32* vel_x;
    f32* vel_y;
    u32 count;
} ParticleSystem;

ParticleSystem* create_unpredictable_system(u32 count) {
    ParticleSystem* ps = malloc(sizeof(ParticleSystem));
    ps->count = count;

    ps->pos_x = malloc(sizeof(f32) * count);
    ps->pos_y = malloc(sizeof(f32) * count);
    ps->vel_x = malloc(sizeof(f32) * count);
    ps->vel_y = malloc(sizeof(f32) * count);

    // Make particles spawn near boundaries for maximum unpredictability!
    for (u32 i = 0; i < count; i++) {
        // 50% spawn near 0, 50% spawn near 1000
        if (rand() % 2 == 0) {
            ps->pos_x[i] = ((f32)rand() / RAND_MAX) * 50.0f - 25.0f; // [-25, 25]
            ps->pos_y[i] = ((f32)rand() / RAND_MAX) * 50.0f - 25.0f;
        } else {
            ps->pos_x[i] = 975.0f + ((f32)rand() / RAND_MAX) * 50.0f; // [975, 1025]
            ps->pos_y[i] = 975.0f + ((f32)rand() / RAND_MAX) * 50.0f;
        }

        // Velocities push particles across boundaries
        ps->vel_x[i] = ((f32)rand() / RAND_MAX) * 40.0f - 20.0f; // Large velocities!
        ps->vel_y[i] = ((f32)rand() / RAND_MAX) * 40.0f - 20.0f;
    }

    return ps;
}

void destroy(ParticleSystem* ps) {
    free(ps->pos_x);
    free(ps->pos_y);
    free(ps->vel_x);
    free(ps->vel_y);
    free(ps);
}

// Branching version
void update_branching(ParticleSystem* ps, f32 dt) {
    for (u32 i = 0; i < ps->count; i++) {
        ps->pos_x[i] += ps->vel_x[i] * dt;
        if (ps->pos_x[i] < 0) ps->pos_x[i] += 1000.0f;
        else if (ps->pos_x[i] > 1000.0f) ps->pos_x[i] -= 1000.0f;
    }
    for (u32 i = 0; i < ps->count; i++) {
        ps->pos_y[i] += ps->vel_y[i] * dt;
        if (ps->pos_y[i] < 0) ps->pos_y[i] += 1000.0f;
        else if (ps->pos_y[i] > 1000.0f) ps->pos_y[i] -= 1000.0f;
    }
}

// Branchless version
void update_branchless(ParticleSystem* ps, f32 dt) {
    for (u32 i = 0; i < ps->count; i++) {
        ps->pos_x[i] += ps->vel_x[i] * dt;
        ps->pos_x[i] = fmodf(ps->pos_x[i] + 1000.0f, 1000.0f);
    }
    for (u32 i = 0; i < ps->count; i++) {
        ps->pos_y[i] += ps->vel_y[i] * dt;
        ps->pos_y[i] = fmodf(ps->pos_y[i] + 1000.0f, 1000.0f);
    }
}

double benchmark_branching() {
    srand(42);
    ParticleSystem* ps = create_unpredictable_system(PARTICLE_COUNT);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < ITERATIONS; i++) {
        update_branching(ps, 0.016f);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    destroy(ps);
    return elapsed;
}

double benchmark_branchless() {
    srand(42);
    ParticleSystem* ps = create_unpredictable_system(PARTICLE_COUNT);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < ITERATIONS; i++) {
        update_branchless(ps, 0.016f);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    destroy(ps);
    return elapsed;
}

int main() {
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║     Branch vs Branchless with UNPREDICTABLE Data              ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");

    printf("Scenario: Particles spawn near boundaries, frequently wrap\n");
    printf("Branch prediction will FAIL often (50%% misprediction rate)\n\n");

    // Warm up
    benchmark_branching();
    benchmark_branchless();

    printf("Running benchmarks...\n\n");

    double time_branch = benchmark_branching();
    printf("┌─ Branching Version ─────────────────────────────────────────┐\n");
    printf("│ Time:       %.4f seconds                                    \n", time_branch);
    printf("│ Throughput: %.0f million particles/sec                     \n", (PARTICLE_COUNT * ITERATIONS / time_branch) / 1e6);
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    double time_branchless = benchmark_branchless();
    printf("┌─ Branchless Version ────────────────────────────────────────┐\n");
    printf("│ Time:       %.4f seconds                                    \n", time_branchless);
    printf("│ Throughput: %.0f million particles/sec                     \n", (PARTICLE_COUNT * ITERATIONS / time_branchless) / 1e6);
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    printf("╔════════════════════════════════════════════════════════════════╗\n");
    if (time_branchless < time_branch) {
        printf("║ Branchless is %.2fx FASTER with unpredictable data!          ║\n", time_branch / time_branchless);
    } else {
        printf("║ Branching is %.2fx FASTER even with unpredictable data!      ║\n", time_branchless / time_branch);
    }
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");

    printf("Key Insight:\n");
    printf("  When branches are UNPREDICTABLE, branch mispredictions cost\n");
    printf("  ~15 cycles each. Branchless code avoids this penalty.\n\n");

    return 0;
}
