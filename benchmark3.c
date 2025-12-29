/*
 * Complete DoD Journey Benchmark
 *
 * Shows the progression:
 * OOP → DoD (SoA) → DoD + SIMD
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <arm_neon.h>
#include "types.h"

#define PARTICLE_COUNT 1000000
#define ITERATIONS 100

// OOP version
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

// DoD version
typedef struct {
    f32* pos_x;
    f32* pos_y;
    f32* vel_x;
    f32* vel_y;
    unsigned int* colors;
    f32* lifetimes;
    u32 count;
} ParticleSystem_DoD;

ParticleSystem_DoD* create_dod(u32 count) {
    ParticleSystem_DoD* ps = malloc(sizeof(ParticleSystem_DoD));
    ps->count = count;

    ps->pos_x = aligned_alloc(16, sizeof(f32) * count);
    ps->pos_y = aligned_alloc(16, sizeof(f32) * count);
    ps->vel_x = aligned_alloc(16, sizeof(f32) * count);
    ps->vel_y = aligned_alloc(16, sizeof(f32) * count);
    ps->colors = malloc(sizeof(unsigned int) * count);
    ps->lifetimes = malloc(sizeof(f32) * count);

    for (u32 i = 0; i < count; i++) {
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

void update_dod_simd(ParticleSystem_DoD* ps, f32 dt) {
    float32x4_t dt_vec = vdupq_n_f32(dt);
    float32x4_t bound = vdupq_n_f32(1000.0f);
    float32x4_t zero = vdupq_n_f32(0.0f);

    // Process X axis
    u32 i;
    for (i = 0; i < ps->count - 3; i += 4) {
        float32x4_t pos = vld1q_f32(&ps->pos_x[i]);
        float32x4_t vel = vld1q_f32(&ps->vel_x[i]);

        pos = vmlaq_f32(pos, vel, dt_vec);

        uint32x4_t under_mask = vcltq_f32(pos, zero);
        float32x4_t correction_under = vbslq_f32(under_mask, bound, zero);
        pos = vaddq_f32(pos, correction_under);

        uint32x4_t over_mask = vcgtq_f32(pos, bound);
        float32x4_t correction_over = vbslq_f32(over_mask, bound, zero);
        pos = vsubq_f32(pos, correction_over);

        vst1q_f32(&ps->pos_x[i], pos);
    }

    // Remainder
    for (; i < ps->count; i++) {
        ps->pos_x[i] += ps->vel_x[i] * dt;
        if (ps->pos_x[i] < 0) ps->pos_x[i] += 1000.0f;
        else if (ps->pos_x[i] > 1000.0f) ps->pos_x[i] -= 1000.0f;
    }

    // Process Y axis
    for (i = 0; i < ps->count - 3; i += 4) {
        float32x4_t pos = vld1q_f32(&ps->pos_y[i]);
        float32x4_t vel = vld1q_f32(&ps->vel_y[i]);

        pos = vmlaq_f32(pos, vel, dt_vec);

        uint32x4_t under_mask = vcltq_f32(pos, zero);
        float32x4_t correction_under = vbslq_f32(under_mask, bound, zero);
        pos = vaddq_f32(pos, correction_under);

        uint32x4_t over_mask = vcgtq_f32(pos, bound);
        float32x4_t correction_over = vbslq_f32(over_mask, bound, zero);
        pos = vsubq_f32(pos, correction_over);

        vst1q_f32(&ps->pos_y[i], pos);
    }

    for (; i < ps->count; i++) {
        ps->pos_y[i] += ps->vel_y[i] * dt;
        if (ps->pos_y[i] < 0) ps->pos_y[i] += 1000.0f;
        else if (ps->pos_y[i] > 1000.0f) ps->pos_y[i] -= 1000.0f;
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

double benchmark_dod_simd() {
    srand(42);
    ParticleSystem_DoD* ps = create_dod(PARTICLE_COUNT);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < ITERATIONS; i++) {
        update_dod_simd(ps, 0.016f);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    destroy_dod(ps);
    return elapsed;
}

int main() {
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║              The Complete DoD Journey                         ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");

    printf("Particles:  %d\n", PARTICLE_COUNT);
    printf("Iterations: %d\n", ITERATIONS);
    printf("Total ops:  %d million particle updates\n\n", (PARTICLE_COUNT * ITERATIONS) / 1000000);

    // Warm up
    printf("Warming up...\n");
    benchmark_oop();
    benchmark_dod();
    benchmark_dod_simd();

    printf("\nRunning benchmarks...\n\n");

    // OOP
    printf("┌─ Step 1: Object-Oriented (Baseline) ───────────────────────┐\n");
    double time_oop = benchmark_oop();
    printf("│ Approach: Array of Structures                               │\n");
    printf("│ Time:     %.4f seconds                                      │\n", time_oop);
    printf("│ Speed:    %.0f million particles/sec                        │\n", (PARTICLE_COUNT * ITERATIONS / time_oop) / 1e6);
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    // DoD
    printf("┌─ Step 2: Data-Oriented Design ─────────────────────────────┐\n");
    double time_dod = benchmark_dod();
    printf("│ Approach: Structure of Arrays (SoA)                         │\n");
    printf("│ Time:     %.4f seconds                                      │\n", time_dod);
    printf("│ Speed:    %.0f million particles/sec                        │\n", (PARTICLE_COUNT * ITERATIONS / time_dod) / 1e6);
    printf("│ Speedup:  %.2fx faster than OOP                             │\n", time_oop / time_dod);
    printf("│ Gain:     Better cache utilization, sequential access       │\n");
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    // SIMD
    printf("┌─ Step 3: DoD + SIMD Vectorization ─────────────────────────┐\n");
    double time_simd = benchmark_dod_simd();
    printf("│ Approach: SoA + ARM NEON (4x f32 per instruction)           │\n");
    printf("│ Time:     %.4f seconds                                      │\n", time_simd);
    printf("│ Speed:    %.0f million particles/sec                        │\n", (PARTICLE_COUNT * ITERATIONS / time_simd) / 1e6);
    printf("│ Speedup:  %.2fx faster than OOP                             │\n", time_oop / time_simd);
    printf("│ Speedup:  %.2fx faster than scalar DoD                      │\n", time_dod / time_simd);
    printf("│ Gain:     Process 4 particles per instruction               │\n");
    printf("└──────────────────────────────────────────────────────────────┘\n\n");

    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ FINAL RESULTS                                                  ║\n");
    printf("╠════════════════════════════════════════════════════════════════╣\n");
    printf("║ Total speedup: %.2fx (from OOP to DoD+SIMD)                   ║\n", time_oop / time_simd);
    printf("║                                                                ║\n");
    printf("║ Breakdown:                                                     ║\n");
    printf("║   • Memory layout (AoS→SoA): %.2fx                            ║\n", time_oop / time_dod);
    printf("║   • SIMD vectorization:      %.2fx                            ║\n", time_dod / time_simd);
    printf("║   • Combined effect:         %.2fx                            ║\n", time_oop / time_simd);
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");

    printf("Key DoD Principles Demonstrated:\n");
    printf("  1. Think in data transformations, not object methods\n");
    printf("  2. Organize memory for sequential access (cache-friendly)\n");
    printf("  3. Separate hot data from cold data\n");
    printf("  4. Enable SIMD with proper data layout\n");
    printf("  5. Measure performance - let data guide decisions!\n\n");

    return 0;
}
