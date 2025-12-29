/*
 * Object-Oriented Particle System (Baseline)
 *
 * This uses the classic "Array of Structures" (AoS) approach.
 * Each particle is a self-contained object with all its data.
 *
 * MEMORY LAYOUT PROBLEM:
 * When we update positions, we load entire Particle structs (32 bytes each).
 * We only need position (8 bytes) and velocity (8 bytes), but we pull in
 * color (4 bytes) and lifetime (4 bytes) too - wasting 12 bytes per particle.
 *
 * On a 64-byte cache line, we get only 2 particles, but use only 75% of useful data.
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define PARTICLE_COUNT 1000000
#define ITERATIONS 100

// Classic OOP approach: Each particle is a complete object
typedef struct {
    float pos_x, pos_y;      // 8 bytes - accessed EVERY frame
    float vel_x, vel_y;      // 8 bytes - accessed EVERY frame
    unsigned int color;      // 4 bytes - accessed only for rendering (NOT in this benchmark)
    float lifetime;          // 4 bytes - accessed occasionally
    // Total: 24 bytes per particle
    // Padding: likely 8 bytes on 64-bit systems -> 32 bytes total
} Particle;

typedef struct {
    Particle* particles;
    int count;
} ParticleSystem;

ParticleSystem* create_particle_system(int count) {
    ParticleSystem* ps = malloc(sizeof(ParticleSystem));
    ps->count = count;
    ps->particles = malloc(sizeof(Particle) * count);

    // Initialize with random values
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

// The hot path: called 60 times per second
void update_particles(ParticleSystem* ps, float dt) {
    // Problem: We're iterating through Particle objects
    // Each iteration loads 32 bytes but only uses 16 bytes (pos + vel)
    for (int i = 0; i < ps->count; i++) {
        Particle* p = &ps->particles[i];

        // Update position based on velocity
        p->pos_x += p->vel_x * dt;
        p->pos_y += p->vel_y * dt;

        // Simple boundary wrapping
        if (p->pos_x < 0) p->pos_x += 1000.0f;
        if (p->pos_x > 1000.0f) p->pos_x -= 1000.0f;
        if (p->pos_y < 0) p->pos_y += 1000.0f;
        if (p->pos_y > 1000.0f) p->pos_y -= 1000.0f;
    }
}

void destroy_particle_system(ParticleSystem* ps) {
    free(ps->particles);
    free(ps);
}

double benchmark() {
    srand(42); // Consistent results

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
    printf("=== Object-Oriented Particle System (AoS) ===\n");
    printf("Particles: %d\n", PARTICLE_COUNT);
    printf("Iterations: %d\n", ITERATIONS);
    printf("Struct size: %zu bytes\n\n", sizeof(Particle));

    double time = benchmark();

    printf("Total time: %.4f seconds\n", time);
    printf("Time per iteration: %.4f ms\n", (time / ITERATIONS) * 1000);
    printf("Particles per second: %.0f million\n",
           (PARTICLE_COUNT * ITERATIONS / time) / 1e6);

    return 0;
}
