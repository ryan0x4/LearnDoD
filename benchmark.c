/*
 * Benchmark Comparison Tool
 *
 * Runs both OOP and DoD implementations side-by-side
 * and shows the performance difference.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define PARTICLE_COUNT 1000000
#define ITERATIONS 100

// ============================================================================
// OOP Implementation (inline for comparison)
// ============================================================================

typedef struct {
    float pos_x, pos_y;
    float vel_x, vel_y;
    unsigned int color;
    float lifetime;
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
        ps->particles[i].pos_x = (float)(rand() % 1000);
        ps->particles[i].pos_y = (float)(rand() % 1000);
        ps->particles[i].vel_x = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        ps->particles[i].vel_y = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        ps->particles[i].color = rand();
        ps->particles[i].lifetime = 100.0f;
    }

    return ps;
}

void update_oop(ParticleSystem_OOP* ps, float dt) {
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
// DoD Implementation (inline for comparison)
// ============================================================================

typedef struct {
    float* pos_x;
    float* pos_y;
    float* vel_x;
    float* vel_y;
    unsigned int* colors;
    float* lifetimes;
    int count;
} ParticleSystem_DoD;

ParticleSystem_DoD* create_dod(int count) {
    ParticleSystem_DoD* ps = malloc(sizeof(ParticleSystem_DoD));
    ps->count = count;

    ps->pos_x = malloc(sizeof(float) * count);
    ps->pos_y = malloc(sizeof(float) * count);
    ps->vel_x = malloc(sizeof(float) * count);
    ps->vel_y = malloc(sizeof(float) * count);
    ps->colors = malloc(sizeof(unsigned int) * count);
    ps->lifetimes = malloc(sizeof(float) * count);

    for (int i = 0; i < count; i++) {
        ps->pos_x[i] = (float)(rand() % 1000);
        ps->pos_y[i] = (float)(rand() % 1000);
        ps->vel_x[i] = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        ps->vel_y[i] = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        ps->colors[i] = rand();
        ps->lifetimes[i] = 100.0f;
    }

    return ps;
}

void update_dod(ParticleSystem_DoD* ps, float dt) {
    for (int i = 0; i < ps->count; i++) {
        ps->pos_x[i] += ps->vel_x[i] * dt;
        ps->pos_y[i] += ps->vel_y[i] * dt;

        if (ps->pos_x[i] < 0) ps->pos_x[i] += 1000.0f;
        if (ps->pos_x[i] > 1000.0f) ps->pos_x[i] -= 1000.0f;
        if (ps->pos_y[i] < 0) ps->pos_y[i] += 1000.0f;
        if (ps->pos_y[i] > 1000.0f) ps->pos_y[i] -= 1000.0f;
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

int main() {
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║        Data-Oriented Design Performance Comparison             ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");

    printf("Configuration:\n");
    printf("  Particles:  %d\n", PARTICLE_COUNT);
    printf("  Iterations: %d\n", ITERATIONS);
    printf("  Total ops:  %d million particle updates\n\n", (PARTICLE_COUNT * ITERATIONS) / 1000000);

    // Warm up
    printf("Warming up...\n");
    benchmark_oop();
    benchmark_dod();

    printf("\nRunning benchmarks...\n\n");

    // Run OOP
    printf("┌─ Object-Oriented (Array of Structures) ─────────────────────┐\n");
    double time_oop = benchmark_oop();
    printf("│ Time:        %.4f seconds                                  \n", time_oop);
    printf("│ Per frame:   %.4f ms                                       \n", (time_oop / ITERATIONS) * 1000);
    printf("│ Throughput:  %.0f million particles/sec                    \n", (PARTICLE_COUNT * ITERATIONS / time_oop) / 1e6);
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    // Run DoD
    printf("┌─ Data-Oriented (Structure of Arrays) ───────────────────────┐\n");
    double time_dod = benchmark_dod();
    printf("│ Time:        %.4f seconds                                  \n", time_dod);
    printf("│ Per frame:   %.4f ms                                       \n", (time_dod / ITERATIONS) * 1000);
    printf("│ Throughput:  %.0f million particles/sec                    \n", (PARTICLE_COUNT * ITERATIONS / time_dod) / 1e6);
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    // Comparison
    double speedup = time_oop / time_dod;
    double improvement = ((time_oop - time_dod) / time_oop) * 100;

    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ RESULTS                                                        ║\n");
    printf("╠════════════════════════════════════════════════════════════════╣\n");
    printf("║ DoD is %.2fx FASTER than OOP                                  ║\n", speedup);
    printf("║ Performance improvement: %.1f%%                               ║\n", improvement);
    printf("║ Time saved: %.4f seconds                                      ║\n", time_oop - time_dod);
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");

    printf("Why is DoD faster?\n");
    printf("  ✓ Better cache utilization (fewer cache misses)\n");
    printf("  ✓ No wasted memory bandwidth loading unused data\n");
    printf("  ✓ Sequential access enables hardware prefetching\n");
    printf("  ✓ Better potential for SIMD vectorization\n\n");

    if (speedup < 1.5) {
        printf("⚠️  Note: Speedup is lower than expected (should be 3-10x)\n");
        printf("    This might indicate the DoD implementation needs optimization.\n");
        printf("    Check that update_particles() in particle_dod.c is implemented.\n");
    }

    return 0;
}
