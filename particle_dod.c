/*
 * Data-Oriented Particle System
 *
 * This uses "Structure of Arrays" (SoA) approach.
 * Instead of particles as objects, we have arrays of properties.
 *
 * MEMORY LAYOUT ADVANTAGE:
 * When updating positions, we iterate through contiguous position and velocity arrays.
 * Every byte loaded from memory is used. On a 64-byte cache line, we get
 * 8 particles worth of position data (8 f32s * 8 bytes = 64 bytes).
 *
 * Cache utilization: nearly 100% vs 75% in OOP version.
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "types.h"

#define PARTICLE_COUNT 1000000
#define ITERATIONS 100

// DoD approach: Separate arrays for each property
// Hot data (accessed every frame) grouped together
typedef struct {
    // Hot data: accessed in tight loops every frame
    f32* pos_x;           // Positions: separate arrays for X and Y
    f32* pos_y;           // This enables better vectorization too
    f32* vel_x;           // Velocities: same pattern
    f32* vel_y;

    // Cold data: accessed rarely (rendering, special effects)
    unsigned int* colors;   // Only needed when drawing
    f32* lifetimes;       // Only needed for particle aging logic

    int count;
} ParticleSystem;

ParticleSystem* create_particle_system(int count) {
    ParticleSystem* ps = malloc(sizeof(ParticleSystem));
    ps->count = count;

    // Allocate separate contiguous arrays for each property
    ps->pos_x = malloc(sizeof(f32) * count);
    ps->pos_y = malloc(sizeof(f32) * count);
    ps->vel_x = malloc(sizeof(f32) * count);
    ps->vel_y = malloc(sizeof(f32) * count);
    ps->colors = malloc(sizeof(unsigned int) * count);
    ps->lifetimes = malloc(sizeof(f32) * count);

    // Initialize with random values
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

// TODO(human): Implement the Data-Oriented update function
//
// Your task: Transform the OOP update logic into a DoD style.
// Instead of iterating through particle objects, process each property array separately.
//
// Key insights to apply:
// 1. Process all X positions, then all Y positions (better cache usage)
// 2. No need to load color/lifetime data (it's in separate arrays!)
// 3. The CPU prefetcher will love this sequential access pattern
//
// Hints:
// - You'll need separate loops or a single loop accessing the arrays by index
// - Think about: does the boundary wrapping need both X and Y loaded simultaneously?
// - Consider: could this be further optimized with SIMD later?

void update_particles(ParticleSystem* ps, f32 dt) {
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
    srand(42); // Consistent results for comparison

    ParticleSystem* ps = create_particle_system(PARTICLE_COUNT);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < ITERATIONS; i++) {
        update_particles(ps, 0.016f); // 60 FPS = 16ms per frame
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    double elapsed = (end.tv_sec - start.tv_sec) +
                     (end.tv_nsec - start.tv_nsec) / 1e9;

    destroy_particle_system(ps);

    return elapsed;
}

int main() {
    printf("=== Data-Oriented Particle System (SoA) ===\n");
    printf("Particles: %d\n", PARTICLE_COUNT);
    printf("Iterations: %d\n", ITERATIONS);
    printf("Memory layout: Structure of Arrays\n\n");

    double time = benchmark();

    printf("Total time: %.4f seconds\n", time);
    printf("Time per iteration: %.4f ms\n", (time / ITERATIONS) * 1000);
    printf("Particles per second: %.0f million\n",
           (PARTICLE_COUNT * ITERATIONS / time) / 1e6);

    return 0;
}
