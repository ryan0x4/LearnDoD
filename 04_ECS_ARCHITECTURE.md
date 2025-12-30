# Phase 4: Entity-Component Systems (ECS)

## 🎯 Learning Objectives

This phase demonstrates how Data-Oriented Design principles scale from micro-optimizations (particle systems) to **macro-architecture** (entire application design).

**Key Questions:**
- How do we organize thousands of entities with different behaviors?
- Why does OOP inheritance cause cache misses and branch mispredictions?
- How does component composition enable better performance than polymorphism?
- What is archetype optimization and when does it matter?

---

## 📊 What We're Building

A **2D space shooter game simulation** with:
- **Players** (position, velocity, health, weapon)
- **Enemies** (position, velocity, health, AI behavior)
- **Bullets** (position, velocity, damage, owner)
- **Particles** (position, velocity, lifetime)

### Processing Requirements
Each frame we must:
1. **Update physics**: Move all entities with velocity
2. **Update AI**: Enemies chase player
3. **Update weapons**: Spawn bullets on cooldown
4. **Update lifetimes**: Remove expired bullets/particles
5. **Check collisions**: Bullets vs enemies, enemies vs player

Typical game: **10,000-100,000 entities** processed at **60 FPS** (16ms per frame)

---

## 🏗️ Three Architectures

### 1️⃣ OOP Baseline (Inheritance Hierarchy)

```
        Entity (abstract base)
           |
    +------+------+-------+
    |      |      |       |
 Player  Enemy  Bullet  Particle
```

**OOP Approach:**
```c
struct Entity {
    void (*update)(struct Entity*, f32 dt);  // Virtual function
    f32 x, y;
    f32 vx, vy;
};

struct Player {
    struct Entity base;  // Inheritance
    f32 health;
    f32 weapon_cooldown;
};

struct Enemy {
    struct Entity base;
    f32 health;
    f32 target_x, target_y;
};

// Polymorphic array
Entity* entities[100000];

// Update loop - CACHE NIGHTMARE
for (int i = 0; i < entity_count; i++) {
    entities[i]->update(entities[i], dt);  // Indirect jump per entity!
}
```

**Problems:**
- ❌ **Pointer chasing**: Each entity is heap-allocated randomly
- ❌ **Virtual dispatch**: Function pointer call per entity (branch misprediction)
- ❌ **Mixed hot/cold data**: Health mixed with rarely-used AI data
- ❌ **Poor cache utilization**: Each entity = new cache line

---

### 2️⃣ Simple ECS (Component Arrays)

**ECS Philosophy:**
> "Don't ask what an entity IS. Ask what an entity HAS."

```c
// Component arrays (SoA pattern!)
struct World {
    u32 entity_count;

    // Components (optional per entity)
    f32* pos_x;
    f32* pos_y;
    f32* vel_x;
    f32* vel_y;
    f32* health;
    f32* weapon_cooldown;
    u32* entity_type;  // PLAYER, ENEMY, BULLET, PARTICLE
};

// System: Process entities with velocity
void physics_system(World* world, f32 dt) {
    for (u32 i = 0; i < world->entity_count; i++) {
        world->pos_x[i] += world->vel_x[i] * dt;
        world->pos_y[i] += world->vel_y[i] * dt;
    }
}

// System: Process enemies (need AI)
void ai_system(World* world, f32 player_x, f32 player_y) {
    for (u32 i = 0; i < world->entity_count; i++) {
        if (world->entity_type[i] == ENEMY) {  // Filter by type
            // Update AI
        }
    }
}
```

**Benefits:**
- ✅ **Sequential memory access**: All positions contiguous
- ✅ **No virtual dispatch**: Direct function calls
- ✅ **Hot data together**: Process only what you need
- ✅ **SIMD-friendly**: Can vectorize like particle system

**Remaining Problem:**
- ⚠️ **Sparse iteration**: AI system iterates 100k entities, only 1k are enemies
- ⚠️ **Wasted work**: Checking `entity_type` 100k times

---

### 3️⃣ Archetype ECS (The Real Deal)

**Archetype Concept:**
> "Group entities by their component signature, not their type."

**Archetype** = Unique combination of components

Examples:
- **Archetype A**: [Position, Velocity] → Bullets, Particles (10k entities)
- **Archetype B**: [Position, Velocity, Health, Weapon] → Players (1 entity)
- **Archetype C**: [Position, Velocity, Health, AI] → Enemies (1k entities)

```c
struct Archetype {
    u32 entity_count;
    u32 component_mask;  // Bitmask of which components exist

    // Tightly packed arrays (ONLY the components this archetype has)
    f32* pos_x;
    f32* pos_y;
    f32* vel_x;
    f32* vel_y;
    f32* health;     // Only if this archetype has health
    // ... etc
};

struct World {
    Archetype archetypes[8];  // One per unique component combo
    u32 archetype_count;
};

// System: Physics (processes archetypes with Position + Velocity)
void physics_system(World* world, f32 dt) {
    for (u32 a = 0; a < world->archetype_count; a++) {
        if (has_components(world->archetypes[a], POS | VEL)) {
            Archetype* arch = &world->archetypes[a];

            // TIGHT loop - no type checking, no wasted iterations
            for (u32 i = 0; i < arch->entity_count; i++) {
                arch->pos_x[i] += arch->vel_x[i] * dt;
                arch->pos_y[i] += arch->vel_y[i] * dt;
            }
        }
    }
}
```

**Benefits:**
- ✅ **Dense iteration**: AI system only touches 1k enemies, not 100k entities
- ✅ **Perfect cache utilization**: Only relevant data loaded
- ✅ **Batch processing**: Process 10k bullets in tight loop
- ✅ **Easy parallelization**: Process archetypes on different threads

**This is what Unity DOTS, Bevy, Flecs use!**

---

## 📈 Expected Performance

Based on real-world ECS engines:

| Architecture | Cache Misses | Branch Mispredictions | Expected Speed |
|--------------|--------------|----------------------|----------------|
| OOP | High (random access) | High (virtual dispatch) | **Baseline** |
| Simple ECS | Low (sequential) | Low (direct calls) | **3-5x faster** |
| Archetype ECS | Minimal (dense arrays) | Minimal (tight loops) | **10-20x faster** |

The more entity types and the more complex queries, the bigger the archetype win.

---

## 🛠️ Implementation Plan

### Step 1: OOP Baseline (`game_oop.c`)
- Define `Entity` base struct with function pointer
- Implement `Player`, `Enemy`, `Bullet`, `Particle` structs
- Polymorphic array + virtual dispatch
- **Measure baseline**

### Step 2: Simple ECS (`game_ecs_simple.c`)
- Transform to component arrays
- Implement systems: physics, AI, weapons, lifetime
- Filter by `entity_type` in systems
- **Measure vs OOP** (expect 3-5x)

### Step 3: Archetype ECS (`game_ecs_archetypes.c`)
- Design archetype storage
- Implement component queries
- Dense iteration per archetype
- **Measure vs Simple ECS** (expect 2-4x more)

### Step 4: Analysis
- Compare all three
- Analyze cache behavior
- Identify when archetypes matter most

---

## 🎓 Key Concepts

### Component
A piece of data (position, health, velocity). No behavior!

### Entity
Just an ID. Entities "have" components, they don't "are" a type.

### System
A function that processes entities with specific components.
- Physics system: Needs [Position, Velocity]
- AI system: Needs [Position, Health, AI]
- Render system: Needs [Position, Sprite]

### Archetype
A unique combination of components. Entities with the same components live in the same archetype for cache efficiency.

---

## 💡 When Does ECS Win?

**ECS shines when:**
- ✅ Many entities (10k+)
- ✅ Diverse entity types (5+ types)
- ✅ Systems need to filter by components
- ✅ Hot loops iterate over subsets of entities

**OOP is fine when:**
- Small number of objects (<1k)
- Homogeneous types (all same components)
- Not performance-critical

**Real-world examples using ECS:**
- Unity DOTS (game engine)
- Bevy (Rust game engine)
- Flecs (C ECS library)
- Our Machinery (now defunct, but was cutting-edge)

---

## 🔬 What You'll Learn

### Architectural Skills
- Designing component schemas
- Query pattern implementation
- Memory layout at scale

### Performance Skills
- Cache analysis with heterogeneous data
- Branch prediction with polymorphism
- Archetype optimization strategies

### Conceptual Skills
- Composition over inheritance (for real!)
- Data-driven vs object-oriented thinking
- Separation of data and behavior at architectural level

---

## 🧪 Benchmark Design

We'll simulate a typical game frame:

```
Game State:
- 1 player
- 100 enemies
- 1000 bullets
- 2000 particles
─────────────────
Total: 3101 entities

Per Frame (16ms budget @ 60 FPS):
1. Physics: Update all positions
2. AI: Enemies track player
3. Weapons: Spawn bullets
4. Lifetime: Remove expired entities
5. (Skip collision for simplicity)

Run: 10,000 frames
Measure: Total time
```

---

## 📚 References

- [Data-Oriented Design by Richard Fabian](https://www.dataorienteddesign.com/dodbook/)
- [Unity DOTS Documentation](https://docs.unity3d.com/Packages/com.unity.entities@latest)
- [Overwatch Gameplay Architecture](https://www.youtube.com/watch?v=W3aieHjyNvw) (Blizzard)
- [Building a Data-Oriented Entity System](https://www.youtube.com/watch?v=0_Byw9UMn9g) (Mike Acton)

---

**Ready to build!** 🚀

We'll start with the OOP baseline to establish our measurement target, then systematically transform to ECS while measuring each step.
