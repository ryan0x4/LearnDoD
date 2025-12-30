/*
 * OOP Baseline: Traditional inheritance-based game architecture
 *
 * This demonstrates the PROBLEMS with object-oriented design:
 * - Virtual dispatch (function pointers) = branch mispredictions
 * - Heap-allocated entities = pointer chasing, cache misses
 * - Mixed hot/cold data = wasted cache lines
 * - Polymorphic arrays = random memory access patterns
 *
 * Entity types:
 * - Player: Controlled entity with weapon
 * - Enemy: AI-driven entity that chases player
 * - Bullet: Fast-moving projectile
 * - Particle: Visual effect with lifetime
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "types.h"

// ============================================================================
// Entity Types (for runtime type checking)
// ============================================================================

typedef enum {
    ENTITY_PLAYER,
    ENTITY_ENEMY,
    ENTITY_BULLET,
    ENTITY_PARTICLE,
} EntityType;

// ============================================================================
// Base Entity (Abstract)
// ============================================================================

// Forward declaration
struct Entity;

// Virtual function pointer type
typedef void (*UpdateFunc)(struct Entity*, f32 dt, struct Entity** all_entities, u32 entity_count);

struct Entity {
    // Virtual function table (manual vtable)
    UpdateFunc update;

    // Common data
    EntityType type;
    f32 x, y;       // Position
    f32 vx, vy;     // Velocity
    u8 alive;       // Is entity active?
};

// ============================================================================
// Player Entity
// ============================================================================

struct Player {
    struct Entity base;  // Inheritance via composition

    f32 health;
    f32 weapon_cooldown;
};

void player_update(struct Entity* self, f32 dt, struct Entity** all_entities, u32 entity_count) {
    struct Player* player = (struct Player*)self;

    // Update position
    self->x += self->vx * dt;
    self->y += self->vy * dt;

    // Boundary wrapping
    if (self->x < 0) self->x += 1000.0f;
    if (self->x >= 1000.0f) self->x -= 1000.0f;
    if (self->y < 0) self->y += 1000.0f;
    if (self->y >= 1000.0f) self->y -= 1000.0f;

    // Update weapon cooldown
    if (player->weapon_cooldown > 0) {
        player->weapon_cooldown -= dt;
    }
}

struct Player* player_create(f32 x, f32 y) {
    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    p->base.update = player_update;
    p->base.type = ENTITY_PLAYER;
    p->base.x = x;
    p->base.y = y;
    p->base.vx = 0;
    p->base.vy = 0;
    p->base.alive = 1;
    p->health = 100.0f;
    p->weapon_cooldown = 0.0f;
    return p;
}

// ============================================================================
// Enemy Entity
// ============================================================================

struct Enemy {
    struct Entity base;

    f32 health;
    f32 speed;  // Movement speed toward player
};

void enemy_update(struct Entity* self, f32 dt, struct Entity** all_entities, u32 entity_count) {
    struct Enemy* enemy = (struct Enemy*)self;

    // Find player (expensive search every frame!)
    f32 player_x = 500.0f;
    f32 player_y = 500.0f;

    for (u32 i = 0; i < entity_count; i++) {
        if (all_entities[i]->type == ENTITY_PLAYER && all_entities[i]->alive) {
            player_x = all_entities[i]->x;
            player_y = all_entities[i]->y;
            break;
        }
    }

    // TODO(human): Implement enemy AI movement
    // Calculate direction toward player and update velocity
    // Hint: Use dx = player_x - self->x, dy = player_y - self->y
    // Normalize the direction and multiply by enemy->speed
    // Handle the case where enemy is already at player position (avoid divide by zero)
    f32 dx = player_x - self->x;
    f32 dy = player_y - self->y;
    f32 distanceReciprocal = 1 / sqrt(dx*dx + dy*dy);
    if (distanceReciprocal > 10.0f) {
        self->vx = 0;
        self->vy = 0;
        return;
    }
    self->vx = (dx * distanceReciprocal) * enemy->speed;
    self->vy = (dy * distanceReciprocal) * enemy->speed;

    // Update position (after velocity is set)
    self->x += self->vx * dt;
    self->y += self->vy * dt;

    // Boundary wrapping
    if (self->x < 0) self->x += 1000.0f;
    if (self->x >= 1000.0f) self->x -= 1000.0f;
    if (self->y < 0) self->y += 1000.0f;
    if (self->y >= 1000.0f) self->y -= 1000.0f;
}

struct Enemy* enemy_create(f32 x, f32 y) {
    struct Enemy* e = (struct Enemy*)malloc(sizeof(struct Enemy));
    e->base.update = enemy_update;
    e->base.type = ENTITY_ENEMY;
    e->base.x = x;
    e->base.y = y;
    e->base.vx = 0;
    e->base.vy = 0;
    e->base.alive = 1;
    e->health = 50.0f;
    e->speed = 30.0f;  // pixels per second
    return e;
}

// ============================================================================
// Bullet Entity
// ============================================================================

struct Bullet {
    struct Entity base;

    f32 lifetime;
    f32 damage;
};

void bullet_update(struct Entity* self, f32 dt, struct Entity** all_entities, u32 entity_count) {
    struct Bullet* bullet = (struct Bullet*)self;

    // Update position
    self->x += self->vx * dt;
    self->y += self->vy * dt;

    // Lifetime disabled for sustained benchmark load
    // bullet->lifetime -= dt;
    // if (bullet->lifetime <= 0) {
    //     self->alive = 0;
    // }

    // Boundary wrapping (changed from death to wrapping for sustained load)
    if (self->x < 0) self->x += 1000.0f;
    if (self->x >= 1000.0f) self->x -= 1000.0f;
    if (self->y < 0) self->y += 1000.0f;
    if (self->y >= 1000.0f) self->y -= 1000.0f;
}

struct Bullet* bullet_create(f32 x, f32 y, f32 vx, f32 vy) {
    struct Bullet* b = (struct Bullet*)malloc(sizeof(struct Bullet));
    b->base.update = bullet_update;
    b->base.type = ENTITY_BULLET;
    b->base.x = x;
    b->base.y = y;
    b->base.vx = vx;
    b->base.vy = vy;
    b->base.alive = 1;
    b->lifetime = 2.0f;  // 2 seconds
    b->damage = 10.0f;
    return b;
}

// ============================================================================
// Particle Entity
// ============================================================================

struct Particle {
    struct Entity base;

    f32 lifetime;
    u32 color;
};

void particle_update(struct Entity* self, f32 dt, struct Entity** all_entities, u32 entity_count) {
    struct Particle* particle = (struct Particle*)self;

    // Update position
    self->x += self->vx * dt;
    self->y += self->vy * dt;

    // Lifetime disabled for sustained benchmark load
    // particle->lifetime -= dt;
    // if (particle->lifetime <= 0) {
    //     self->alive = 0;
    // }

    // Boundary wrapping
    if (self->x < 0) self->x += 1000.0f;
    if (self->x >= 1000.0f) self->x -= 1000.0f;
    if (self->y < 0) self->y += 1000.0f;
    if (self->y >= 1000.0f) self->y -= 1000.0f;
}

struct Particle* particle_create(f32 x, f32 y, f32 vx, f32 vy) {
    struct Particle* p = (struct Particle*)malloc(sizeof(struct Particle));
    p->base.update = particle_update;
    p->base.type = ENTITY_PARTICLE;
    p->base.x = x;
    p->base.y = y;
    p->base.vx = vx;
    p->base.vy = vy;
    p->base.alive = 1;
    p->lifetime = 1.0f;
    p->color = 0xFF6600;
    return p;
}

// ============================================================================
// World (Polymorphic Entity Container)
// ============================================================================

#define MAX_ENTITIES 10000

struct World {
    struct Entity* entities[MAX_ENTITIES];  // Polymorphic array (cache nightmare!)
    u32 entity_count;
};

struct World* world_create() {
    struct World* world = (struct World*)malloc(sizeof(struct World));
    world->entity_count = 0;
    return world;
}

void world_add_entity(struct World* world, struct Entity* entity) {
    if (world->entity_count < MAX_ENTITIES) {
        world->entities[world->entity_count++] = entity;
    }
}

void world_update(struct World* world, f32 dt) {
    // Virtual dispatch loop - TERRIBLE for cache and branch prediction
    for (u32 i = 0; i < world->entity_count; i++) {
        if (world->entities[i]->alive) {
            // CACHE MISS: entities[i] is random heap location
            // BRANCH MISPREDICTION: update() points to different functions
            world->entities[i]->update(world->entities[i], dt, world->entities, world->entity_count);
        }
    }

    // Remove dead entities (expensive!)
    u32 write = 0;
    for (u32 read = 0; read < world->entity_count; read++) {
        if (world->entities[read]->alive) {
            world->entities[write++] = world->entities[read];
        } else {
            free(world->entities[read]);  // Heap deallocation
        }
    }
    world->entity_count = write;
}

void world_destroy(struct World* world) {
    for (u32 i = 0; i < world->entity_count; i++) {
        free(world->entities[i]);
    }
    free(world);
}

// ============================================================================
// Main (for testing)
// ============================================================================

int main() {
    printf("=== OOP Game Architecture ===\n\n");

    // Create world
    struct World* world = world_create();

    // Spawn entities (typical game scene)
    world_add_entity(world, (struct Entity*)player_create(500.0f, 500.0f));

    for (u32 i = 0; i < 100; i++) {
        f32 x = (f32)(rand() % 1000);
        f32 y = (f32)(rand() % 1000);
        world_add_entity(world, (struct Entity*)enemy_create(x, y));
    }

    for (u32 i = 0; i < 1000; i++) {
        f32 x = (f32)(rand() % 1000);
        f32 y = (f32)(rand() % 1000);
        f32 vx = ((f32)rand() / RAND_MAX) * 200.0f - 100.0f;
        f32 vy = ((f32)rand() / RAND_MAX) * 200.0f - 100.0f;
        world_add_entity(world, (struct Entity*)bullet_create(x, y, vx, vy));
    }

    for (u32 i = 0; i < 2000; i++) {
        f32 x = (f32)(rand() % 1000);
        f32 y = (f32)(rand() % 1000);
        f32 vx = ((f32)rand() / RAND_MAX) * 100.0f - 50.0f;
        f32 vy = ((f32)rand() / RAND_MAX) * 100.0f - 50.0f;
        world_add_entity(world, (struct Entity*)particle_create(x, y, vx, vy));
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
