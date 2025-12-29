/*
 * Branchless Data-Oriented Particle System
 *
 * This version eliminates branches to avoid CPU pipeline stalls
 * from branch mispredictions.
 *
 * BRANCH PREDICTION PROBLEM:
 * The CPU pipeline speculatively executes instructions before knowing
 * which branch will be taken. When the guess is wrong, the pipeline
 * must be flushed (~15 wasted cycles per misprediction).
 *
 * BRANCHLESS ADVANTAGE:
 * Every particle executes the SAME instruction sequence.
 * No guessing, no pipeline flushes, perfect for SIMD later.
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "types.h"

#define PARTICLE_COUNT 1000000
#define ITERATIONS 100

typedef struct {
    f32* pos_x;
    f32* pos_y;
    f32* vel_x;
    f32* vel_y;
    unsigned int* colors;
    f32* lifetimes;
    u32 count;
} ParticleSystem;

ParticleSystem* create_particle_system(u32 count) {
    ParticleSystem* ps = malloc(sizeof(ParticleSystem));
    ps->count = count;

    ps->pos_x = malloc(sizeof(f32) * count);
    ps->pos_y = malloc(sizeof(f32) * count);
    ps->vel_x = malloc(sizeof(f32) * count);
    ps->vel_y = malloc(sizeof(f32) * count);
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

// TODO(human): Implement branchless particle update
//
// Your task: Rewrite the update logic WITHOUT using if/else statements.
//
// Current branching version:
//   if (ps->pos_x[i] < 0) ps->pos_x[i] += 1000.0f;
//   else if (ps->pos_x[i] > 1000.0f) ps->pos_x[i] -= 1000.0f;
//
// Branchless approaches to consider:
//
// 1. Using fmodf (floating-point modulo):
//    - fmodf(value, 1000.0f) wraps to [0, 1000)
//    - But handles negative differently: fmodf(-5, 1000) = -5, not 995
//    - Need to ensure positive input: fmodf(pos + 1000.0f, 1000.0f) works!
//
// 2. Using conditional assignment (may compile to CMOV):
//    - Compute both outcomes, select one based on condition
//    - Example: result = condition ? value_a : value_b;
//    - Compiler might use CMOV instruction (no branch!)
//
// 3. Using arithmetic masks:
//    - Convert boolean to 0.0f or 1.0f
//    - Multiply by correction amount
//    - Example: correction = (pos < 0) * 1000.0f;
//
// Hints:
// - fmodf is in math.h (already included)
// - Test with small values first: fmodf(-5 + 1000, 1000) = 995 ✓
// - The modulo approach is often fastest and most elegant
// - Your implementation must handle BOTH < 0 and > 1000 cases
//
// Performance target:
// - Eliminate all branch mispredictions
// - Should be 2-3x faster than your branching DoD version
// - Total speedup vs OOP: 5-8x

void update_particles(ParticleSystem* ps, f32 dt) {
    // TODO(human): Implement branchless update using boolean arithmetic
    //
    // Pattern to use:
    //   f32 correction_under = (pos < 0);        // Becomes 0.0f or 1.0f
    //   f32 correction_over = (pos > 1000.0f);   // Becomes 0.0f or 1.0f
    //   pos = pos + (correction_under * 1000.0f) - (correction_over * 1000.0f);
    //
    // This compiles to FCSEL instructions (conditional select) - no branches!
    //
    // Remember: You have two loops (X and Y), process each axis separately.
    // Alternative branchless approach using fmodf
    // This is mathematically cleaner and may optimize better
    for (u32 i = 0; i < ps->count; i++) {
        ps->pos_x[i] += ps->vel_x[i] * dt;
        ps->pos_x[i] = fmodf(ps->pos_x[i] + 1000.0f, 1000.0f);
    }

    for (u32 i = 0; i < ps->count; i++) {
        ps->pos_y[i] += ps->vel_y[i] * dt;
        ps->pos_y[i] = fmodf(ps->pos_y[i] + 1000.0f, 1000.0f);
    }
}

void destroy_particle_system(ParticleSystem* ps) {
    free(ps->pos_x);
    free(ps->pos_y);
    free(ps->vel_x);
    free(ps->vel_y);
    free(ps->colors);
    free(ps->lifetimes);
    free(ps);
}

double benchmark() {
    srand(42);
    ParticleSystem* ps = create_particle_system(PARTICLE_COUNT);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < ITERATIONS; i++) {
        update_particles(ps, 0.016f);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    destroy_particle_system(ps);
    return elapsed;
}

int main() {
    printf("=== Branchless Data-Oriented Particle System ===\n");
    printf("Particles: %d\n", PARTICLE_COUNT);
    printf("Iterations: %d\n", ITERATIONS);
    printf("Memory layout: Structure of Arrays (SoA)\n");
    printf("Branch prediction: ELIMINATED\n\n");

    double time = benchmark();

    printf("Total time: %.4f seconds\n", time);
    printf("Time per iteration: %.4f ms\n", (time / ITERATIONS) * 1000);
    printf("Particles per second: %.0f million\n",
           (PARTICLE_COUNT * ITERATIONS / time) / 1e6);

    return 0;
}
