/*
 * Three-Way Benchmark Comparison
 *
 * Compares:
 * 1. OOP (Array of Structures)
 * 2. DoD (Structure of Arrays)
 * 3. DoD Branchless (SoA + no branches)
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "types.h"

#define PARTICLE_COUNT 1000000
#define ITERATIONS 100

// ============================================================================
// OOP Implementation
// ============================================================================

typedef struct {
    f32 pos_x, pos_y;
    f32 vel_x, vel_y;
    unsigned int color;
    f32 lifetime;
} Particle_OOP;

typedef struct {
    Particle_OOP* particles;
    int count;
} ParticleSystem_OOP;

ParticleSystem_OOP* create_oop(int count) {
    ParticleSystem_OOP* ps = malloc(sizeof(ParticleSystem_OOP));
    ps->count = count;
    ps->particles = malloc(sizeof(Particle_OOP) * count);

    for (int i = 0; i < count; i++) {
        ps->particles[i].pos_x = (f32)(rand() % 1000);
        ps->particles[i].pos_y = (f32)(rand() % 1000);
        ps->particles[i].vel_x = ((f32)rand() / RAND_MAX) * 2.0f - 1.0f;
        ps->particles[i].vel_y = ((f32)rand() / RAND_MAX) * 2.0f - 1.0f;
        ps->particles[i].color = rand();
        ps->particles[i].lifetime = 100.0f;
    }

    return ps;
}

void update_oop(ParticleSystem_OOP* ps, f32 dt) {
    for (int i = 0; i < ps->count; i++) {
        Particle_OOP* p = &ps->particles[i];
        p->pos_x += p->vel_x * dt;
        p->pos_y += p->vel_y * dt;
        if (p->pos_x < 0) p->pos_x += 1000.0f;
        if (p->pos_x > 1000.0f) p->pos_x -= 1000.0f;
        if (p->pos_y < 0) p->pos_y += 1000.0f;
        if (p->pos_y > 1000.0f) p->pos_y -= 1000.0f;
    }
}

void destroy_oop(ParticleSystem_OOP* ps) {
    free(ps->particles);
    free(ps);
}

// ============================================================================
// DoD Implementation (with branches)
// ============================================================================

typedef struct {
    f32* pos_x;
    f32* pos_y;
    f32* vel_x;
    f32* vel_y;
    unsigned int* colors;
    f32* lifetimes;
    int count;
} ParticleSystem_DoD;

ParticleSystem_DoD* create_dod(int count) {
    ParticleSystem_DoD* ps = malloc(sizeof(ParticleSystem_DoD));
    ps->count = count;

    ps->pos_x = malloc(sizeof(f32) * count);
    ps->pos_y = malloc(sizeof(f32) * count);
    ps->vel_x = malloc(sizeof(f32) * count);
    ps->vel_y = malloc(sizeof(f32) * count);
    ps->colors = malloc(sizeof(unsigned int) * count);
    ps->lifetimes = malloc(sizeof(f32) * count);

    for (int i = 0; i < count; i++) {
        ps->pos_x[i] = (f32)(rand() % 1000);
        ps->pos_y[i] = (f32)(rand() % 1000);
        ps->vel_x[i] = ((f32)rand() / RAND_MAX) * 2.0f - 1.0f;
        ps->vel_y[i] = ((f32)rand() / RAND_MAX) * 2.0f - 1.0f;
        ps->colors[i] = rand();
        ps->lifetimes[i] = 100.0f;
    }

    return ps;
}

void update_dod(ParticleSystem_DoD* ps, f32 dt) {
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

void update_dod_branchless(ParticleSystem_DoD* ps, f32 dt) {
    for (u32 i = 0; i < ps->count; i++) {
        ps->pos_x[i] += ps->vel_x[i] * dt;
        ps->pos_x[i] = fmodf(ps->pos_x[i] + 1000.0f, 1000.0f);
    }
    for (u32 i = 0; i < ps->count; i++) {
        ps->pos_y[i] += ps->vel_y[i] * dt;
        ps->pos_y[i] = fmodf(ps->pos_y[i] + 1000.0f, 1000.0f);
    }
}

void destroy_dod(ParticleSystem_DoD* ps) {
    free(ps->pos_x);
    free(ps->pos_y);
    free(ps->vel_x);
    free(ps->vel_y);
    free(ps->colors);
    free(ps->lifetimes);
    free(ps);
}

// ============================================================================
// Benchmarking
// ============================================================================

double benchmark_oop() {
    srand(42);
    ParticleSystem_OOP* ps = create_oop(PARTICLE_COUNT);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < ITERATIONS; i++) {
        update_oop(ps, 0.016f);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    destroy_oop(ps);
    return elapsed;
}

double benchmark_dod() {
    srand(42);
    ParticleSystem_DoD* ps = create_dod(PARTICLE_COUNT);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < ITERATIONS; i++) {
        update_dod(ps, 0.016f);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    destroy_dod(ps);
    return elapsed;
}

double benchmark_dod_branchless() {
    srand(42);
    ParticleSystem_DoD* ps = create_dod(PARTICLE_COUNT);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < ITERATIONS; i++) {
        update_dod_branchless(ps, 0.016f);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    destroy_dod(ps);
    return elapsed;
}

int main() {
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║          Complete DoD Performance Comparison                  ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");

    printf("Configuration:\n");
    printf("  Particles:  %d\n", PARTICLE_COUNT);
    printf("  Iterations: %d\n", ITERATIONS);
    printf("  Total ops:  %d million particle updates\n\n", (PARTICLE_COUNT * ITERATIONS) / 1000000);

    // Warm up
    printf("Warming up...\n");
    benchmark_oop();
    benchmark_dod();
    benchmark_dod_branchless();

    printf("\nRunning benchmarks...\n\n");

    // Run all three
    printf("┌─ 1. Object-Oriented (Array of Structures) ─────────────────┐\n");
    double time_oop = benchmark_oop();
    printf("│ Time:        %.4f seconds                                  \n", time_oop);
    printf("│ Throughput:  %.0f million particles/sec                    \n", (PARTICLE_COUNT * ITERATIONS / time_oop) / 1e6);
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    printf("┌─ 2. Data-Oriented (Structure of Arrays + Branches) ────────┐\n");
    double time_dod = benchmark_dod();
    printf("│ Time:        %.4f seconds                                  \n", time_dod);
    printf("│ Throughput:  %.0f million particles/sec                    \n", (PARTICLE_COUNT * ITERATIONS / time_dod) / 1e6);
    printf("│ Speedup:     %.2fx vs OOP                                  \n", time_oop / time_dod);
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    printf("┌─ 3. Data-Oriented BRANCHLESS (SoA + No Branches) ──────────┐\n");
    double time_branchless = benchmark_dod_branchless();
    printf("│ Time:        %.4f seconds                                  \n", time_branchless);
    printf("│ Throughput:  %.0f million particles/sec                    \n", (PARTICLE_COUNT * ITERATIONS / time_branchless) / 1e6);
    printf("│ Speedup:     %.2fx vs OOP                                  \n", time_oop / time_branchless);
    printf("│ Speedup:     %.2fx vs DoD (branching)                      \n", time_dod / time_branchless);
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    // Final comparison
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ FINAL RESULTS                                                  ║\n");
    printf("╠════════════════════════════════════════════════════════════════╣\n");
    printf("║ Branchless DoD is %.2fx FASTER than OOP                       ║\n", time_oop / time_branchless);
    printf("║ Branch elimination gained: %.2fx additional speedup           ║\n", time_dod / time_branchless);
    printf("║ Total improvement: %.1f%%                                     ║\n", ((time_oop - time_branchless) / time_oop) * 100);
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");

    printf("Key Takeaways:\n");
    printf("  1. Memory layout (AoS→SoA): %.2fx improvement\n", time_oop / time_dod);
    printf("  2. Branch elimination: %.2fx additional improvement\n", time_dod / time_branchless);
    printf("  3. Combined effect: %.2fx total (not just additive!)\n", time_oop / time_branchless);
    printf("  4. CPU pipeline efficiency: CRITICAL for performance\n\n");

    return 0;
}
