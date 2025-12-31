# Phase 5: Job Systems (Task-Based Parallelism)

> **Status:** Future learning - builds on completed Phases 1-4
>
> **Prerequisites:** Understanding of DoD principles, ECS architecture, and single-threaded optimization

---

## 🎯 What You'll Learn

**Job systems unlock the remaining 87.5% of your CPU!**

After Phase 4, you have:
- ✅ Archetype ECS: 2.19x faster than OOP (single-threaded)
- ✅ Using 1 of 8 CPU cores (12.5% CPU utilization)
- ❌ 7 cores sitting idle while your game runs

**Job systems add:** 5-7x additional speedup by using all 8 cores.

**Combined potential:** 10-15x faster than naive OOP!

---

## 📖 What Are Job Systems?

### Definition

**Job System = Smart multithreading for game engines**

Instead of manually creating threads, you:
1. Break work into small **jobs** (tasks: "update 100 enemies")
2. Submit jobs to a **job queue**
3. **Worker threads** automatically grab jobs and execute them
4. **Dependencies** ensure correct execution order

### Why Not Traditional Multithreading?

**Traditional threading (bad):**
```c
// Manual thread management - rigid and inefficient
pthread_t physics_thread;
pthread_t ai_thread;

pthread_create(&physics_thread, NULL, physics_update, world);
pthread_create(&ai_thread, NULL, ai_update, world);

pthread_join(physics_thread, NULL);  // Wait
pthread_join(ai_thread, NULL);
```

**Problems:**
- ❌ Thread creation overhead (10,000 cycles per create/join)
- ❌ Load imbalance (physics 10ms, AI 2ms → AI thread idles 8ms)
- ❌ Hard to scale (need to rewrite for 16 cores)
- ❌ Coarse-grained (one big task per thread)

**Job systems (good):**
```c
// Task-based - flexible and efficient
Job* job1 = schedule_job(js, update_players);      // 100 entities
Job* job2 = schedule_job(js, update_enemies);      // 100 entities
Job* job3 = schedule_job(js, update_bullets);      // 1000 entities
Job* job4 = schedule_job(js, update_particles);    // 2000 entities

// Worker threads automatically distribute work!
// If job1 finishes early, that worker steals job3 or job4
```

**Benefits:**
- ✅ Threads created once at startup (no overhead)
- ✅ Dynamic load balancing (work stealing)
- ✅ Automatic scaling (works on 4 cores, 8 cores, 128 cores!)
- ✅ Fine-grained (many small tasks)

---

## 🔗 How This Builds on Your DoD Knowledge

### Your Archetype ECS is PERFECT for Job Systems

Remember your Phase 4 code:

```c
void physics_system(struct World* world, f32 dt) {
    // Process player archetype
    for (u32 i = 0; i < world->players.count; i++) {
        world->players.pos_x[i] += world->players.vel_x[i] * dt;
    }

    // Process enemy archetype
    for (u32 i = 0; i < world->enemies.count; i++) {
        world->enemies.pos_x[i] += world->enemies.vel_x[i] * dt;
    }

    // Process bullet archetype
    for (u32 i = 0; i < world->bullets.count; i++) {
        world->bullets.pos_x[i] += world->bullets.vel_x[i] * dt;
    }
}
```

**This is PERFECT for parallelization!** Each archetype loop is independent.

**With job system:**
```c
void physics_system_parallel(struct World* world, JobSystem* js, f32 dt) {
    // Schedule 4 jobs that can run in parallel
    Job* job1 = schedule_job(js, physics_players_job, &world->players, dt);
    Job* job2 = schedule_job(js, physics_enemies_job, &world->enemies, dt);
    Job* job3 = schedule_job(js, physics_bullets_job, &world->bullets, dt);
    Job* job4 = schedule_job(js, physics_particles_job, &world->particles, dt);

    // Wait for all to complete
    wait_for_jobs(js, 4, job1, job2, job3, job4);
}

// Each job runs on different core!
void physics_players_job(void* data, f32 dt) {
    PlayerArchetype* players = (PlayerArchetype*)data;
    for (u32 i = 0; i < players->count; i++) {
        // Runs on Core 1
        players->pos_x[i] += players->vel_x[i] * dt;
    }
}
```

**Result:** 4 cores working simultaneously instead of 1!

---

## 📊 Expected Performance Impact

### Your Current Results (Phase 4)

```
Archetype ECS (single-threaded):
Time: 0.084s for 10,000 frames
CPU: 1 core at 100%, 7 cores at 0%
```

### With Job System (multi-threaded)

```
Archetype ECS + Job System:
Time: ~0.012s for 10,000 frames (7x faster!)
CPU: 8 cores at ~85% (near-perfect utilization)
```

**Why not perfect 8x?**
- Synchronization overhead (threads waiting for dependencies)
- Cache coherence overhead (cores sharing memory)
- Some work can't be parallelized (Amdahl's Law)
- Realistic: 5-7x speedup on 8 cores

### Complete DoD Journey Performance

```
OOP baseline:          0.186s  (1 core, naive code)
Phase 1-3 (SoA+SIMD):  0.079s  (1 core, 2.36x faster)
Phase 4 (Archetype):   0.084s  (1 core, 2.19x faster)
Phase 5 (Jobs):        0.012s  (8 cores, 15.5x faster total!) 🚀
```

---

## 🏗️ Job System Architecture

### Core Components

```c
// 1. Job structure
typedef struct Job {
    void (*function)(void* data);     // Function to execute
    void* data;                        // Job-specific data
    struct Job* dependencies[8];       // Jobs that must complete first
    u32 dependency_count;
    atomic_int ref_count;              // For waiting
} Job;

// 2. Job queue (lock-free)
typedef struct JobQueue {
    Job* jobs[10000];
    atomic_uint head;
    atomic_uint tail;
} JobQueue;

// 3. Job system
typedef struct JobSystem {
    JobQueue queue;
    pthread_t workers[8];              // Worker threads
    atomic_bool shutdown;
    pthread_cond_t job_available;      // Wake sleeping workers
    pthread_mutex_t mutex;
} JobSystem;
```

### Worker Thread Pattern

```c
void* worker_thread(void* data) {
    JobSystem* js = (JobSystem*)data;

    while (!js->shutdown) {
        Job* job = steal_job(js);      // Grab job from queue

        if (job && dependencies_met(job)) {
            job->function(job->data);   // Execute!
            mark_complete(job);
        } else {
            // No work? Sleep instead of spinning
            pthread_cond_wait(&js->job_available, &js->mutex);
        }
    }

    return NULL;
}
```

### Work Stealing Algorithm

```c
// Each worker has own deque (double-ended queue)
Job* steal_job(JobSystem* js, int worker_id) {
    // Try to pop from own queue first (LIFO - cache-hot!)
    Job* job = pop_local(js, worker_id);

    if (job) return job;

    // Own queue empty? Steal from other workers! (FIFO)
    for (int i = 0; i < js->worker_count; i++) {
        if (i == worker_id) continue;

        job = steal_remote(js, i);     // Steal oldest job
        if (job) return job;
    }

    return NULL;  // No work available
}
```

**Why this is smart:**
- Local pops are cache-hot (just worked on related data)
- Stealing takes oldest jobs (likely bigger, more work remaining)
- Balances load automatically (idle workers steal from busy workers)

---

## 🎓 Learning Path

### Week 1: Job System Basics

**Build a minimal job system:**
1. Create worker threads (cores - 1)
2. Implement job queue (simple mutex-based)
3. Schedule jobs and wait for completion
4. Test with your archetype ECS

**Goal:** Parallelize physics system (4 archetypes = 4 jobs)

### Week 2: Dependencies

**Add dependency tracking:**
1. Jobs can depend on other jobs
2. Implement reference counting
3. Physics must complete before rendering
4. Test frame pipelining

**Example:**
```c
Job* physics = schedule_job(js, physics_system);
Job* render = schedule_job(js, render_system);
add_dependency(render, physics);  // Render waits for physics
```

### Week 3: Work Stealing

**Optimize load balancing:**
1. Implement per-worker deques
2. Add work stealing logic
3. Benchmark with imbalanced loads
4. Compare vs simple queue

**Expected:** 20-30% better CPU utilization

### Week 4: Advanced Topics

**Production features:**
1. Lock-free queue (CAS operations)
2. Job priorities (critical path first)
3. Thread affinity (pin to cores)
4. Profiling integration

---

## ⚠️ Critical Considerations

### Problem 1: Thread Oversubscription

**BAD: Too many threads**
```c
// Creating 100 threads on 8-core machine
for (int i = 0; i < 100; i++) {
    pthread_create(&workers[i], ...);  // Context switching nightmare!
}
```

**GOOD: Match core count**
```c
int cpu_count = sysconf(_SC_NPROCESSORS_ONLN);  // 8
int worker_count = cpu_count - 1;  // 7 (leave 1 for OS)
```

### Problem 2: Busy-Waiting

**BAD: Spin forever**
```c
while (true) {
    Job* job = steal_job(js);
    if (job) execute(job);
    // Thread uses 100% CPU even when idle!
}
```

**GOOD: Sleep when idle**
```c
while (!shutdown) {
    Job* job = steal_job(js);
    if (job) {
        execute(job);
    } else {
        pthread_cond_wait(&job_available, &mutex);  // Sleep!
    }
}
```

**Impact:** Idle threads don't block other programs (Chrome, Discord, etc.)

### Problem 3: Cache Coherence

**Multiple threads modifying nearby data = false sharing:**

```c
// BAD: Workers write to adjacent memory
struct WorkerStats {
    u64 jobs_completed[8];  // Each worker updates own counter
};

// Core 0 writes jobs_completed[0] → Invalidates cache line
// Core 1 reads jobs_completed[1] → Cache miss! (same 64-byte line)
```

**GOOD: Pad to cache line size**
```c
struct WorkerStats {
    u64 jobs_completed;
    u8 padding[56];  // Total 64 bytes (cache line size)
} __attribute__((aligned(64)));

WorkerStats stats[8];  // Now each on separate cache line!
```

### Problem 4: Data Races

**Your DoD code is naturally safe!**

```c
// Safe: Different archetypes, no shared data
Job* job1 = schedule(update_enemies);   // Writes to enemies archetype
Job* job2 = schedule(update_bullets);   // Writes to bullets archetype
// No race condition - different memory!

// Unsafe: Shared state
Job* job1 = schedule(enemy_attack_player);  // Writes player.health
Job* job2 = schedule(trap_damage_player);   // Writes player.health
// RACE CONDITION! Two threads, one variable!
```

**Solution: Event-based communication**
```c
// Instead of direct modification, write events:
DamageEvent events[MAX_EVENTS];
atomic_uint event_count;

void enemy_attack_job() {
    u32 slot = atomic_fetch_add(&event_count, 1);  // Thread-safe!
    events[slot] = (DamageEvent){enemy_id, player_id, 10};
}

// Later, single thread applies all events:
void apply_damage_job() {
    for (u32 i = 0; i < event_count; i++) {
        players.health[events[i].target] -= events[i].damage;
    }
}
```

---

## 📚 Resources

### Essential Reading

1. **"Game Engine Architecture" by Jason Gregory**
   - Chapter 15: Runtime Engine Architecture
   - Covers job systems in depth

2. **Unity Job System Documentation**
   - https://docs.unity3d.com/Manual/JobSystem.html
   - See real-world API design

3. **Naughty Dog GDC Talks**
   - "Parallelizing the Naughty Dog Engine Using Fibers"
   - How Uncharted/Last of Us parallelizes

4. **Mike Acton's Talks**
   - "Data-Oriented Design and C++"
   - Connects DoD to parallelism

### Code Libraries to Study

1. **Taskflow** (Modern C++ task parallelism)
   - https://github.com/taskflow/taskflow
   - Clean API, well-documented

2. **enkiTS** (Lightweight C++ task scheduler)
   - https://github.com/dougbinks/enkiTS
   - Simple, embeddable

3. **Marl** (Google's task scheduler)
   - https://github.com/google/marl
   - Used in production graphics drivers

### Papers

1. **"Work-Stealing Queue" by Arora et al.**
   - Theory behind work stealing

2. **"The Art of Multiprocessor Programming"**
   - Lock-free algorithms, memory models

---

## 🎯 Project: Parallelize Your Archetype ECS

### Goal

Transform your single-threaded archetype ECS to multi-threaded with job system.

### Milestones

**Milestone 1: Minimal Job System (1 week)**
- [ ] Create job structure and queue
- [ ] Spawn worker threads (cores - 1)
- [ ] Implement schedule_job() and wait_for_job()
- [ ] Test with single job

**Milestone 2: Parallelize Physics (1 week)**
- [ ] Split physics system into 4 jobs (one per archetype)
- [ ] Schedule all 4 jobs
- [ ] Wait for completion
- [ ] Benchmark: Expect 2-3x speedup

**Milestone 3: Add Dependencies (1 week)**
- [ ] Implement job dependencies
- [ ] Physics must complete before rendering
- [ ] Test with complex dependency graph
- [ ] Benchmark: Maintain speedup, correct ordering

**Milestone 4: Work Stealing (1 week)**
- [ ] Implement per-worker deques
- [ ] Add work stealing logic
- [ ] Test with imbalanced workloads
- [ ] Benchmark: Expect 3-5x speedup (better load balance)

**Milestone 5: Production Features (2 weeks)**
- [ ] Lock-free queue (CAS operations)
- [ ] Sleep/wake instead of spinning
- [ ] Thread affinity (optional)
- [ ] Profiling and metrics
- [ ] Benchmark: Expect 5-7x speedup, low overhead

### Success Criteria

```
Target performance (8-core machine):
- Archetype ECS (single-threaded): 0.084s
- Archetype ECS + Jobs:            0.012-0.017s
- Speedup: 5-7x
- CPU utilization: 85-95% across all cores
- Context switches: <1000 per second (htop)
- Other programs: Still responsive (Chrome, Discord work fine)
```

---

## 💡 Key Insights to Remember

### 1. Job Systems ARE Multithreading (But Smarter)

Traditional threading: Manual, rigid, high overhead
Job systems: Automated, flexible, low overhead

### 2. DoD Enables Safe Parallelism

Archetype separation = natural data isolation = no race conditions!

### 3. Leave Resources for the OS

Create cores-1 threads, sleep when idle, default priority.
Your game should be a "good citizen" on the system.

### 4. Memory Bandwidth Can Be Bottleneck

Even with 8 cores, if data isn't cache-friendly, you'll hit RAM bandwidth limits.
DoD from Phases 1-4 becomes ESSENTIAL with job systems!

### 5. Profile, Don't Assume

Job overhead, lock contention, cache coherence - measure everything!
"Always measure" from Phase 2 applies even more here.

---

## 🚀 Beyond Job Systems

After mastering job systems, consider:

1. **GPU Compute** (CUDA, OpenCL, Compute Shaders)
   - 1000s of cores instead of 8
   - Same DoD principles apply!

2. **SIMD + Job Systems**
   - Combine Phase 3 (SIMD) with Phase 5 (Jobs)
   - 4 elements per instruction × 8 cores = 32x potential!

3. **Distributed Systems**
   - Apply job system concepts to networked servers
   - Same patterns at larger scale

4. **Custom Allocators**
   - Thread-local allocators for job data
   - Eliminate malloc contention

---

## 🎓 Final Thoughts

**You've completed the DoD fundamentals:**
- ✅ Phase 1: Memory layout (cache optimization)
- ✅ Phase 2: Branch prediction (pipeline optimization)
- ✅ Phase 3: SIMD (data-level parallelism)
- ✅ Phase 4: ECS (architectural optimization)

**Job systems are the final piece:**
- ⏳ Phase 5: Job systems (thread-level parallelism)

**Combined, these techniques deliver 10-100x speedups** - the difference between:
- 60 FPS with 1,000 entities (naive OOP)
- 60 FPS with 100,000 entities (DoD + ECS + Jobs)

This is how AAA games, physics engines, and rendering systems achieve their performance. You now have the foundation to build production-quality high-performance code!

**When you're ready, dive in. The patterns you've learned will serve you well.** 🚀

---

*Phase 5 guide prepared: 2025-12-30*
*Prerequisites: Phases 1-4 complete*
*Estimated time: 4-6 weeks*
*Difficulty: Advanced (multithreading is hard!)*
*Reward: 5-7x additional speedup*
