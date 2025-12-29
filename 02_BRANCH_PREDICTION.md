# Phase 2: Branch Prediction & Branchless Programming

## The Hidden Performance Killer

Your DoD implementation is **2.62x faster** than OOP, but it still has a weakness:

```c
if (ps->pos_x[i] < 0) ps->pos_x[i] += 1000.0f;
else if (ps->pos_x[i] > 1000.0f) ps->pos_x[i] -= 1000.0f;
```

These innocent-looking `if` statements cause **branch mispredictions** that stall the CPU pipeline.

## How CPUs Execute Code

Modern CPUs use **instruction pipelining** to execute multiple instructions simultaneously:

```
Cycle:  1    2    3    4    5    6    7    8
Inst1: [F] [D] [E] [M] [W]
Inst2:     [F] [D] [E] [M] [W]
Inst3:         [F] [D] [E] [M] [W]
Inst4:             [F] [D] [E] [M] [W]

Legend: F=Fetch, D=Decode, E=Execute, M=Memory, W=WriteBack
```

**The Problem**: When the CPU encounters a branch (`if`), it doesn't know which way to go until the condition is evaluated. So it **guesses** (branch prediction).

### When Prediction Fails

```
// CPU guesses this will be false (particle in bounds)
if (ps->pos_x[i] < 0) ps->pos_x[i] += 1000.0f;

// Reality: 2% of particles are out of bounds
// Result: 2% misprediction rate × 1,000,000 particles = 20,000 pipeline flushes
// Cost: ~15 cycles per flush = 300,000 wasted cycles
```

## Your Current Code Analysis

**8 branches per particle**:
- 4 in X loop: `< 0`, `> 1000`, (implicit else), next iteration check
- 4 in Y loop: `< 0`, `> 1000`, (implicit else), next iteration check

**Misprediction estimate**:
- Particles wrap around randomly (~2% of the time per axis)
- Expected mispredictions: ~2% × 100M operations = 2M pipeline flushes
- Wasted cycles: 2M × 15 = **30 million CPU cycles thrown away**

## The Branchless Solution

Instead of asking the CPU to predict, we **always execute the same path**:

### Approach 1: Conditional Move (Compiler's Choice)
```c
// Ternary operator may compile to CMOV instruction (no branch!)
ps->pos_x[i] = (ps->pos_x[i] < 0) ? ps->pos_x[i] + 1000.0f : ps->pos_x[i];
ps->pos_x[i] = (ps->pos_x[i] > 1000.0f) ? ps->pos_x[i] - 1000.0f : ps->pos_x[i];
```

### Approach 2: Mathematical Wrapping (Always Predictable)
```c
// Use fmodf or custom math to wrap values
// No branches, pure arithmetic
pos_x[i] = fmodf(pos_x[i] + 1000.0f, 1000.0f);  // Simplified example
```

### Approach 3: Bit Manipulation (Integer Domain)
```c
// If using integer positions, can use bit masking
// Only works for power-of-2 boundaries
pos_x[i] = pos_x[i] & BOUNDARY_MASK;
```

## Expected Performance Gain

**Current**: 2.62x faster than OOP (with branches)
**After branchless**: 5-8x faster than OOP

Why?
- Eliminate ~2M pipeline flushes
- Enable better instruction-level parallelism
- Prepare code for SIMD vectorization (next phase)

## Your Challenge

Transform your `update_particles()` function to eliminate ALL branches while maintaining identical behavior.

## Verification Strategy

The benchmark will verify correctness by:
1. Using same random seed (42)
2. Comparing final particle positions between branching and branchless versions
3. Ensuring they match exactly (or within floating-point epsilon)

## Pro Tips

1. **Test correctness first** - Branchless code can be tricky
2. **Check assembly output** - `gcc -S -O3 -march=native particle_dod_branchless.c`
3. **Profile with perf** - `perf stat -e branches,branch-misses ./benchmark`
4. **Think in data flow** - Every particle ALWAYS gets the same operations, just different values
