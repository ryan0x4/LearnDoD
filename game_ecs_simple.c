/*
 * Simple ECS: Component-based architecture
 *
 * This demonstrates the TRANSFORMATION from OOP to ECS:
 * - Inheritance → Component arrays (SoA pattern from Phase 1!)
 * - Virtual dispatch → Direct system calls
 * - Polymorphic array → Parallel component arrays
 * - Mixed data → Separated hot/cold data
 *
 * Still has one limitation:
 * - Systems iterate ALL entities, filtering by type (sparse iteration)
 * - Archetype ECS will fix this!
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "types.h"

// ============================================================================
// Entity Types (for filtering in systems)
// ============================================================================

typedef enum {
    ENTITY_PLAYER,
    ENTITY_ENEMY,
    ENTITY_BULLET,
    ENTITY_PARTICLE,
} EntityType;

// ============================================================================
// World (Component Arrays - SoA Pattern!)
// ============================================================================

#define MAX_ENTITIES 10000

struct World {
    u32 entity_count;

    // Components - ALL entities stored in parallel arrays
    EntityType* type;      // What kind of entity?
    u8* alive;             // Is entity active?

    // Common components (almost all entities)
    f32* pos_x;
    f32* pos_y;
    f32* vel_x;
    f32* vel_y;

    // Specialized components (sparse - only some entities have these)
    f32* health;           // Player, Enemy only
    f32* weapon_cooldown;  // Player only
    f32* speed;            // Enemy only
    f32* lifetime;         // Bullet, Particle only (unused for sustained load)
    f32* damage;           // Bullet only
    u32* color;            // Particle only

    // Player tracking (for AI system)
    u32 player_index;      // Cache player location
    u8 has_player;
};

struct World* world_create() {
    struct World* world = (struct World*)malloc(sizeof(struct World));
    world->entity_count = 0;
    world->has_player = 0;

    // Allocate component arrays
    world->type = (EntityType*)malloc(MAX_ENTITIES * sizeof(EntityType));
    world->alive = (u8*)malloc(MAX_ENTITIES * sizeof(u8));

    world->pos_x = (f32*)malloc(MAX_ENTITIES * sizeof(f32));
    world->pos_y = (f32*)malloc(MAX_ENTITIES * sizeof(f32));
    world->vel_x = (f32*)malloc(MAX_ENTITIES * sizeof(f32));
    world->vel_y = (f32*)malloc(MAX_ENTITIES * sizeof(f32));

    world->health = (f32*)malloc(MAX_ENTITIES * sizeof(f32));
    world->weapon_cooldown = (f32*)malloc(MAX_ENTITIES * sizeof(f32));
    world->speed = (f32*)malloc(MAX_ENTITIES * sizeof(f32));
    world->lifetime = (f32*)malloc(MAX_ENTITIES * sizeof(f32));
    world->damage = (f32*)malloc(MAX_ENTITIES * sizeof(f32));
    world->color = (u32*)malloc(MAX_ENTITIES * sizeof(u32));

    return world;
}

void world_destroy(struct World* world) {
    free(world->type);
    free(world->alive);
    free(world->pos_x);
    free(world->pos_y);
    free(world->vel_x);
    free(world->vel_y);
    free(world->health);
    free(world->weapon_cooldown);
    free(world->speed);
    free(world->lifetime);
    free(world->damage);
    free(world->color);
    free(world);
}

// ============================================================================
// Entity Spawning Functions
// ============================================================================

void spawn_player(struct World* world, f32 x, f32 y) {
    u32 i = world->entity_count++;

    world->type[i] = ENTITY_PLAYER;
    world->alive[i] = 1;
    world->pos_x[i] = x;
    world->pos_y[i] = y;
    world->vel_x[i] = 0;
    world->vel_y[i] = 0;
    world->health[i] = 100.0f;
    world->weapon_cooldown[i] = 0.0f;

    world->player_index = i;
    world->has_player = 1;
}

void spawn_enemy(struct World* world, f32 x, f32 y) {
    u32 i = world->entity_count++;

    world->type[i] = ENTITY_ENEMY;
    world->alive[i] = 1;
    world->pos_x[i] = x;
    world->pos_y[i] = y;
    world->vel_x[i] = 0;
    world->vel_y[i] = 0;
    world->health[i] = 50.0f;
    world->speed[i] = 30.0f;
}

void spawn_bullet(struct World* world, f32 x, f32 y, f32 vx, f32 vy) {
    u32 i = world->entity_count++;

    world->type[i] = ENTITY_BULLET;
    world->alive[i] = 1;
    world->pos_x[i] = x;
    world->pos_y[i] = y;
    world->vel_x[i] = vx;
    world->vel_y[i] = vy;
    world->lifetime[i] = 2.0f;
    world->damage[i] = 10.0f;
}

void spawn_particle(struct World* world, f32 x, f32 y, f32 vx, f32 vy) {
    u32 i = world->entity_count++;

    world->type[i] = ENTITY_PARTICLE;
    world->alive[i] = 1;
    world->pos_x[i] = x;
    world->pos_y[i] = y;
    world->vel_x[i] = vx;
    world->vel_y[i] = vy;
    world->lifetime[i] = 1.0f;
    world->color[i] = 0xFF6600;
}

// ============================================================================
// SYSTEMS (Data Transformations)
// ============================================================================

// System: Update physics (all entities with velocity)
void physics_system(struct World* world, f32 dt) {
    // Sequential access - MUCH better for cache than OOP!
    for (u32 i = 0; i < world->entity_count; i++) {
        if (!world->alive[i]) continue;

        // Update position
        world->pos_x[i] += world->vel_x[i] * dt;
        world->pos_y[i] += world->vel_y[i] * dt;

        // Boundary wrapping (all except bullets)
        if (world->type[i] != ENTITY_BULLET) {
            if (world->pos_x[i] < 0) world->pos_x[i] += 1000.0f;
            if (world->pos_x[i] >= 1000.0f) world->pos_x[i] -= 1000.0f;
            if (world->pos_y[i] < 0) world->pos_y[i] += 1000.0f;
            if (world->pos_y[i] >= 1000.0f) world->pos_y[i] -= 1000.0f;
        } else {
            // Bullets wrap too (sustained load)
            if (world->pos_x[i] < 0) world->pos_x[i] += 1000.0f;
            if (world->pos_x[i] >= 1000.0f) world->pos_x[i] -= 1000.0f;
            if (world->pos_y[i] < 0) world->pos_y[i] += 1000.0f;
            if (world->pos_y[i] >= 1000.0f) world->pos_y[i] -= 1000.0f;
        }
    }
}

// System: Update AI (enemies chase player)
void ai_system(struct World* world) {
    if (!world->has_player) return;

    // Get player position ONCE (not 100 times like OOP!)
    f32 player_x = world->pos_x[world->player_index];
    f32 player_y = world->pos_y[world->player_index];

    // TODO(human): Implement AI system
    // Iterate through all entities (for loop i from 0 to world->entity_count)
    // For each entity:
    //   1. Skip if !world->alive[i]
    //   2. Skip if world->type[i] != ENTITY_ENEMY
    //   3. Calculate dx = player_x - world->pos_x[i]
    //   4. Calculate dy = player_y - world->pos_y[i]
    //   5. Calculate distance = sqrt(dx*dx + dy*dy)
    //   6. If distance < 0.1f, set velocity to 0 and continue
    //   7. Normalize direction and multiply by world->speed[i]
    //   8. Set world->vel_x[i] and world->vel_y[i]
    //
    // This is the SAME logic as enemy_update() in OOP, but operating on arrays!
    // Notice how player position is read ONCE instead of searching every enemy
    for (u32 i = 0; i < world->entity_count; i++) {
        if (!world->alive[i]) continue;
        if (world->type[i] != ENTITY_ENEMY) continue;

        f32 dx = player_x - world->pos_x[i];
        f32 dy = player_y - world->pos_y[i];
        f32 distanceReciprocal = 1/sqrt(dx*dx + dy*dy);
        if (distanceReciprocal > 10.0f) {
            world->vel_x[i] = 0;
            world->vel_y[i] = 0;
            continue;
        }
        world->vel_x[i] = (dx * distanceReciprocal) * world->speed[i];
        world->vel_y[i] = (dy * distanceReciprocal) * world->speed[i];
    }
}

// System: Update weapon cooldowns (player only)
void weapon_system(struct World* world, f32 dt) {
    for (u32 i = 0; i < world->entity_count; i++) {
        if (!world->alive[i]) continue;
        if (world->type[i] != ENTITY_PLAYER) continue;

        if (world->weapon_cooldown[i] > 0) {
            world->weapon_cooldown[i] -= dt;
        }
    }
}

// System: Update lifetimes (bullets and particles) - DISABLED for sustained load
void lifetime_system(struct World* world, f32 dt) {
    // Disabled to maintain sustained entity count
    // In real game, this would expire entities
    (void)world;
    (void)dt;
}

// System: Remove dead entities (compaction)
void cleanup_system(struct World* world) {
    u32 write = 0;
    for (u32 read = 0; read < world->entity_count; read++) {
        if (world->alive[read]) {
            if (write != read) {
                // Move entity from read to write index
                world->type[write] = world->type[read];
                world->alive[write] = world->alive[read];
                world->pos_x[write] = world->pos_x[read];
                world->pos_y[write] = world->pos_y[read];
                world->vel_x[write] = world->vel_x[read];
                world->vel_y[write] = world->vel_y[read];
                world->health[write] = world->health[read];
                world->weapon_cooldown[write] = world->weapon_cooldown[read];
                world->speed[write] = world->speed[read];
                world->lifetime[write] = world->lifetime[read];
                world->damage[write] = world->damage[read];
                world->color[write] = world->color[read];

                // Update player index if player was moved
                if (world->has_player && read == world->player_index) {
                    world->player_index = write;
                }
            }
            write++;
        }
    }
    world->entity_count = write;
}

// Master update: Run all systems
void world_update(struct World* world, f32 dt) {
    physics_system(world, dt);
    ai_system(world);
    weapon_system(world, dt);
    lifetime_system(world, dt);
    cleanup_system(world);
}

// ============================================================================
// Main (for testing)
// ============================================================================

int main() {
    printf("=== Simple ECS Game Architecture ===\n\n");

    // Create world
    struct World* world = world_create();

    // Spawn entities (same as OOP baseline)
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

    printf("Initial entities: %u\n", world->entity_count);
    printf("  1 player\n");
    printf("  100 enemies\n");
    printf("  1000 bullets\n");
    printf("  2000 particles\n\n");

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
    printf("Final entities: %u\n", world->entity_count);
    printf("Time: %.3f seconds\n", elapsed);
    printf("Frames per second: %.1f\n", 10000.0 / elapsed);
    printf("Updates per second: %.1f million\n", (10000.0 * 3101.0 / elapsed) / 1e6);

    world_destroy(world);

    return 0;
}
