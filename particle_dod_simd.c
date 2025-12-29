/*
 * SIMD-Optimized Data-Oriented Particle System
 *
 * Uses ARM NEON intrinsics to process 4 particles simultaneously.
 *
 * SIMD ADVANTAGE:
 * Single instruction processes 4 floats instead of 1.
 * Expected speedup: 3-4x over scalar DoD version.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <arm_neon.h>  // ARM NEON intrinsics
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

    // Align allocations to 16 bytes for SIMD (optional but recommended)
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

// TODO(human): Implement SIMD particle update using NEON intrinsics
//
// Your task: Process 4 particles per iteration using ARM NEON.
//
// Key NEON intrinsics you'll need:
//
// 1. Loading/Storing:
//    float32x4_t vld1q_f32(const float *ptr)     - Load 4 floats
//    void vst1q_f32(float *ptr, float32x4_t vec) - Store 4 floats
//
// 2. Arithmetic:
//    vmlaq_f32(a, b, c)    - Fused multiply-add: a + (b * c)
//    vaddq_f32(a, b)       - Vector add: a + b
//    vsubq_f32(a, b)       - Vector subtract: a - b
//
// 3. Comparisons:
//    vint32x4_t vcltq_f32(a, b)       - Returns mask where a < b
//    uint32x4_t vcgtq_f32(a, b)       - Returns mask where a > b
//
// 4. Conditional select:
//    vbslq_f32(mask, a, b) - Bitwise select: where mask is true, pick a, else b
//
// 5. Utilities:
//    vdupq_n_f32(value)    - Broadcast scalar to all 4 lanes
//
// Strategy:
// - Process the main body in chunks of 4 (i += 4)
// - Handle remainder particles (count % 4) with scalar code
// - For boundary wrapping, use vector masks and vbslq_f32
//
// Example pattern for X axis:
//   float32x4_t dt_vec = vdupq_n_f32(dt);
//   float32x4_t bound = vdupq_n_f32(1000.0f);
//   float32x4_t zero = vdupq_n_f32(0.0f);
//
//   for (u32 i = 0; i < count - 3; i += 4) {
//       float32x4_t pos = vld1q_f32(&pos_x[i]);
//       float32x4_t vel = vld1q_f32(&vel_x[i]);
//
//       // Update: pos += vel * dt
//       pos = vmlaq_f32(pos, vel, dt_vec);
//
//       // Wrap < 0: Create mask where pos < 0, add 1000 where true
//       uint32x4_t under_mask = vcltq_f32(pos, zero);
//       float32x4_t correction_under = vbslq_f32(under_mask, bound, zero);
//       pos = vaddq_f32(pos, correction_under);
//
//       // Wrap > 1000: Create mask where pos > 1000, subtract 1000 where true
//       uint32x4_t over_mask = vcgtq_f32(pos, bound);
//       float32x4_t correction_over = vbslq_f32(over_mask, bound, zero);
//       pos = vsubq_f32(pos, correction_over);
//
//       vst1q_f32(&pos_x[i], pos);
//   }
//
//   // Handle remainder (last 0-3 particles)
//   for (u32 i = (count / 4) * 4; i < count; i++) {
//       pos_x[i] += vel_x[i] * dt;
//       if (pos_x[i] < 0) pos_x[i] += 1000.0f;
//       else if (pos_x[i] > 1000.0f) pos_x[i] -= 1000.0f;
//   }
//
// Expected performance: 3-4x faster than scalar DoD version!

void update_particles(ParticleSystem* ps, f32 dt) {
    // TODO(human): Implement SIMD update for X axis
    float32x4_t dt_vec = vdupq_n_f32(dt);
    float32x4_t bound = vdupq_n_f32(1000.0f);
    float32x4_t zero = vdupq_n_f32(0.0f);

    for (u32 i = 0; i < ps->count - 3; i += 4) {
        float32x4_t pos = vld1q_f32(ps->pos_x + i);
        float32x4_t vel = vld1q_f32(ps->vel_x + i);

        pos = vmlaq_f32(pos, vel, dt_vec);
        
        uint32x4_t over_mask = vcgtq_f32(pos, bound);
        float32x4_t correction_over = vbslq_f32(over_mask, bound, zero);
        pos = vsubq_f32(pos, correction_over);

        uint32x4_t under_mask = vcltq_f32(pos, zero);
        float32x4_t correction_under = vbslq_f32(under_mask, bound, zero);
        pos = vaddq_f32(pos, correction_under);

        vst1q_f32(ps->pos_x + i, pos);
    }

    // TODO(human): Implement SIMD update for Y axis
    for (u32 i = 0; i < ps->count - 3; i += 4) {
        float32x4_t pos = vld1q_f32(ps->pos_y + i);
        float32x4_t vel = vld1q_f32(ps->vel_y + i);

        pos = vmlaq_f32(pos, vel, dt_vec);
        
        uint32x4_t over_mask = vcgtq_f32(pos, bound);
        float32x4_t correction_over = vbslq_f32(over_mask, bound, zero);
        pos = vsubq_f32(pos, correction_over);

        uint32x4_t under_mask = vcltq_f32(pos, zero);
        float32x4_t correction_under = vbslq_f32(under_mask, bound, zero);
        pos = vaddq_f32(pos, correction_under);

        vst1q_f32(ps->pos_y + i, pos);
    }

    u32 simd_end = (ps->count/4) * 4;

    for (u32 i = simd_end; i < ps->count; i++) {
        ps->pos_x[i] += ps->vel_x[i] * dt;

        if (ps->pos_x[i] < 0.0f) ps->pos_x[i] += 1000.0f;
        else if (ps->pos_x[i] > 1000.0f) ps->pos_x[i] -= 1000.0f;
    }

    for (u32 i = simd_end; i < ps->count; i++) {
        ps->pos_y[i] += ps->vel_y[i] * dt;

        if (ps->pos_y[i] < 0.0f) ps->pos_y[i] += 1000.0f;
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
    printf("=== SIMD Data-Oriented Particle System (NEON) ===\n");
    printf("Particles: %d\n", PARTICLE_COUNT);
    printf("Iterations: %d\n", ITERATIONS);
    printf("SIMD width: 4x f32 (128-bit NEON)\n");
    printf("Memory layout: Structure of Arrays (SoA)\n\n");

    double time = benchmark();

    printf("Total time: %.4f seconds\n", time);
    printf("Time per iteration: %.4f ms\n", (time / ITERATIONS) * 1000);
    printf("Particles per second: %.0f million\n",
           (PARTICLE_COUNT * ITERATIONS / time) / 1e6);

    return 0;
}
