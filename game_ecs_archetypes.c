/*
 * Archetype ECS: Production-quality component architecture
 *
 * This demonstrates the SOLUTION to Simple ECS's sparse iteration problem:
 * - Group entities by component signature (archetype)
 * - Each archetype has dense, packed arrays of ONLY its components
 * - Systems iterate archetypes, skipping irrelevant entities entirely
 *
 * Performance win:
 * - AI system: 100 iterations (enemy archetype) instead of 3,101 (all entities)
 * - Physics system: 4 archetype loops instead of 1 giant 3,101-entity loop
 * - Perfect cache locality: Only load data you actually use
 *
 * This is what Unity DOTS, Bevy, Flecs use!
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "types.h"

// ============================================================================
// Archetype Definitions
// ============================================================================

// Player Archetype: Position, Velocity, Health, Weapon
#define MAX_PLAYERS 10

struct PlayerArchetype {
    u32 count;

    // Components
    f32 pos_x[MAX_PLAYERS];
    f32 pos_y[MAX_PLAYERS];
    f32 vel_x[MAX_PLAYERS];
    f32 vel_y[MAX_PLAYERS];
    f32 health[MAX_PLAYERS];
    f32 weapon_cooldown[MAX_PLAYERS];
};

// Enemy Archetype: Position, Velocity, Health, Speed (AI)
#define MAX_ENEMIES 1000

struct EnemyArchetype {
    u32 count;

    // Components
    f32 pos_x[MAX_ENEMIES];
    f32 pos_y[MAX_ENEMIES];
    f32 vel_x[MAX_ENEMIES];
    f32 vel_y[MAX_ENEMIES];
    f32 health[MAX_ENEMIES];
    f32 speed[MAX_ENEMIES];
};

// Bullet Archetype: Position, Velocity, Damage
#define MAX_BULLETS 5000

struct BulletArchetype {
    u32 count;

    // Components
    f32 pos_x[MAX_BULLETS];
    f32 pos_y[MAX_BULLETS];
    f32 vel_x[MAX_BULLETS];
    f32 vel_y[MAX_BULLETS];
    f32 damage[MAX_BULLETS];
};

// Particle Archetype: Position, Velocity, Color
#define MAX_PARTICLES 5000

struct ParticleArchetype {
    u32 count;

    // Components
    f32 pos_x[MAX_PARTICLES];
    f32 pos_y[MAX_PARTICLES];
    f32 vel_x[MAX_PARTICLES];
    f32 vel_y[MAX_PARTICLES];
    u32 color[MAX_PARTICLES];
};

// ============================================================================
// World (Container for All Archetypes)
// ============================================================================

struct World {
    struct PlayerArchetype players;
    struct EnemyArchetype enemies;
    struct BulletArchetype bullets;
    struct ParticleArchetype particles;
};

struct World* world_create() {
    struct World* world = (struct World*)malloc(sizeof(struct World));
    world->players.count = 0;
    world->enemies.count = 0;
    world->bullets.count = 0;
    world->particles.count = 0;
    return world;
}

void world_destroy(struct World* world) {
    free(world);
}

// ============================================================================
// Entity Spawning Functions
// ============================================================================

void spawn_player(struct World* world, f32 x, f32 y) {
    u32 i = world->players.count++;
    world->players.pos_x[i] = x;
    world->players.pos_y[i] = y;
    world->players.vel_x[i] = 0;
    world->players.vel_y[i] = 0;
    world->players.health[i] = 100.0f;
    world->players.weapon_cooldown[i] = 0.0f;
}

void spawn_enemy(struct World* world, f32 x, f32 y) {
    u32 i = world->enemies.count++;
    world->enemies.pos_x[i] = x;
    world->enemies.pos_y[i] = y;
    world->enemies.vel_x[i] = 0;
    world->enemies.vel_y[i] = 0;
    world->enemies.health[i] = 50.0f;
    world->enemies.speed[i] = 30.0f;
}

void spawn_bullet(struct World* world, f32 x, f32 y, f32 vx, f32 vy) {
    u32 i = world->bullets.count++;
    world->bullets.pos_x[i] = x;
    world->bullets.pos_y[i] = y;
    world->bullets.vel_x[i] = vx;
    world->bullets.vel_y[i] = vy;
    world->bullets.damage[i] = 10.0f;
}

void spawn_particle(struct World* world, f32 x, f32 y, f32 vx, f32 vy) {
    u32 i = world->particles.count++;
    world->particles.pos_x[i] = x;
    world->particles.pos_y[i] = y;
    world->particles.vel_x[i] = vx;
    world->particles.vel_y[i] = vy;
    world->particles.color[i] = 0xFF6600;
}

// ============================================================================
// SYSTEMS (Archetype-Based Processing)
// ============================================================================

// System: Update physics (process each archetype separately)
void physics_system(struct World* world, f32 dt) {
    // Process player archetype (1 entity)
    for (u32 i = 0; i < world->players.count; i++) {
        world->players.pos_x[i] += world->players.vel_x[i] * dt;
        world->players.pos_y[i] += world->players.vel_y[i] * dt;

        // Boundary wrapping
        if (world->players.pos_x[i] < 0) world->players.pos_x[i] += 1000.0f;
        if (world->players.pos_x[i] >= 1000.0f) world->players.pos_x[i] -= 1000.0f;
        if (world->players.pos_y[i] < 0) world->players.pos_y[i] += 1000.0f;
        if (world->players.pos_y[i] >= 1000.0f) world->players.pos_y[i] -= 1000.0f;
    }

    // Process enemy archetype (100 entities)
    for (u32 i = 0; i < world->enemies.count; i++) {
        world->enemies.pos_x[i] += world->enemies.vel_x[i] * dt;
        world->enemies.pos_y[i] += world->enemies.vel_y[i] * dt;

        // Boundary wrapping
        if (world->enemies.pos_x[i] < 0) world->enemies.pos_x[i] += 1000.0f;
        if (world->enemies.pos_x[i] >= 1000.0f) world->enemies.pos_x[i] -= 1000.0f;
        if (world->enemies.pos_y[i] < 0) world->enemies.pos_y[i] += 1000.0f;
        if (world->enemies.pos_y[i] >= 1000.0f) world->enemies.pos_y[i] -= 1000.0f;
    }

    // Process bullet archetype (1000 entities)
    for (u32 i = 0; i < world->bullets.count; i++) {
        world->bullets.pos_x[i] += world->bullets.vel_x[i] * dt;
        world->bullets.pos_y[i] += world->bullets.vel_y[i] * dt;

        // Boundary wrapping
        if (world->bullets.pos_x[i] < 0) world->bullets.pos_x[i] += 1000.0f;
        if (world->bullets.pos_x[i] >= 1000.0f) world->bullets.pos_x[i] -= 1000.0f;
        if (world->bullets.pos_y[i] < 0) world->bullets.pos_y[i] += 1000.0f;
        if (world->bullets.pos_y[i] >= 1000.0f) world->bullets.pos_y[i] -= 1000.0f;
    }

    // TODO(human): Process particle archetype physics
    // Copy the pattern from bullets above - update position and wrap boundaries
    // Process all particles in world->particles archetype (2000 entities)
    // This is about 10 lines, identical pattern to bullets
    for (u32 i = 0; i < world->particles.count; i++) {
        world->particles.pos_x[i] += world->particles.vel_x[i] * dt;
        world->particles.pos_y[i] += world->particles.vel_y[i] * dt;

        // Boundary wrapping
        if (world->particles.pos_x[i] < 0) world->particles.pos_x[i] += 1000.0f;
        else if (world->particles.pos_x[i] > 1000.0f) world->particles.pos_x[i] -= 1000.0f;
        if (world->particles.pos_y[i] < 0) world->particles.pos_y[i] += 1000.0f;
        else if (world->particles.pos_y[i] > 1000.0f) world->particles.pos_y[i] -= 1000.0f;
    }
}

// System: Update AI (ONLY processes enemy archetype - 100 entities!)
void ai_system(struct World* world) {
    if (world->players.count == 0) return;

    // Get player position ONCE
    f32 player_x = world->players.pos_x[0];
    f32 player_y = world->players.pos_y[0];

    // Process ONLY enemy archetype - NO type checking needed!
    // This is the key win: 100 iterations instead of 3,101!
    for (u32 i = 0; i < world->enemies.count; i++) {
        f32 dx = player_x - world->enemies.pos_x[i];
        f32 dy = player_y - world->enemies.pos_y[i];
        f32 distanceReciprocal = 1 / sqrt(dx*dx + dy*dy);

        if (distanceReciprocal > 10.0f) {
            world->enemies.vel_x[i] = 0;
            world->enemies.vel_y[i] = 0;
            continue;
        }

        world->enemies.vel_x[i] = (dx * distanceReciprocal) * world->enemies.speed[i];
        world->enemies.vel_y[i] = (dy * distanceReciprocal) * world->enemies.speed[i];
    }
}

// System: Update weapon cooldowns (ONLY processes player archetype - 1 entity!)
void weapon_system(struct World* world, f32 dt) {
    for (u32 i = 0; i < world->players.count; i++) {
        if (world->players.weapon_cooldown[i] > 0) {
            world->players.weapon_cooldown[i] -= dt;
        }
    }
}

// Master update: Run all systems
void world_update(struct World* world, f32 dt) {
    physics_system(world, dt);
    ai_system(world);
    weapon_system(world, dt);
    // No cleanup needed - no entities die in sustained load test
}

// ============================================================================
// Main (for testing)
// ============================================================================

int main() {
    printf("=== Archetype ECS Game Architecture ===\n\n");

    // Create world
    struct World* world = world_create();

    // Spawn entities (same as other versions)
    spawn_player(world, 500.0f, 500.0f);

    for (u32 i = 0; i < 100; i++) {
        f32 x = (f32)(rand() % 1000);
        f32 y = (f32)(rand() % 1000);
        spawn_enemy(world, x, y);
    }

    for (u32 i = 0; i < 1000; i++) {
        f32 x = (f32)(rand() % 1000);
        f32 y = (f32)(rand() % 1000);
        f32 vx = ((f32)rand() / RAND_MAX) * 200.0f - 100.0f;
        f32 vy = ((f32)rand() / RAND_MAX) * 200.0f - 100.0f;
        spawn_bullet(world, x, y, vx, vy);
    }

    for (u32 i = 0; i < 2000; i++) {
        f32 x = (f32)(rand() % 1000);
        f32 y = (f32)(rand() % 1000);
        f32 vx = ((f32)rand() / RAND_MAX) * 100.0f - 50.0f;
        f32 vy = ((f32)rand() / RAND_MAX) * 100.0f - 50.0f;
        spawn_particle(world, x, y, vx, vy);
    }

    u32 total_entities = world->players.count + world->enemies.count +
                         world->bullets.count + world->particles.count;

    printf("Initial entities: %u\n", total_entities);
    printf("  %u players\n", world->players.count);
    printf("  %u enemies\n", world->enemies.count);
    printf("  %u bullets\n", world->bullets.count);
    printf("  %u particles\n\n", world->particles.count);

    // Run simulation
    printf("Running 10,000 frames...\n");

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    f32 dt = 1.0f / 60.0f;  // 60 FPS
    for (u32 frame = 0; frame < 10000; frame++) {
        world_update(world, dt);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    f64 elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Completed!\n\n");
    printf("Final entities: %u\n", total_entities);
    printf("Time: %.3f seconds\n", elapsed);
    printf("Frames per second: %.1f\n", 10000.0 / elapsed);
    printf("Updates per second: %.1f million\n", (10000.0 * 3101.0 / elapsed) / 1e6);

    world_destroy(world);

    return 0;
}
