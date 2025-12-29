# Phase 3: SIMD Vectorization

## What is SIMD?

**SIMD = Single Instruction, Multiple Data**

Instead of processing one value at a time:
```c
// Scalar (traditional): Process 1 particle per iteration
for (int i = 0; i < count; i++) {
    pos_x[i] += vel_x[i] * dt;  // 1 add, 1 multiply
}
```

Process multiple values simultaneously:
```c
// SIMD: Process 4 particles per iteration
for (int i = 0; i < count; i += 4) {
    // Load 4 positions and 4 velocities at once
    // Do 4 multiplies and 4 adds in ONE instruction
    // Store 4 results
}
```

## ARM NEON: Your SIMD Engine

Your ARM CPU has **NEON**, ARM's SIMD instruction set. NEON registers hold 128 bits:

```
NEON Register (128 bits):
┌──────────┬──────────┬──────────┬──────────┐
│  float   │  float   │  float   │  float   │  = 4x f32
│ 32 bits  │ 32 bits  │ 32 bits  │ 32 bits  │
└──────────┴──────────┴──────────┴──────────┘
     [0]        [1]        [2]        [3]
```

One NEON instruction can:
- Add 4 floats to 4 floats → 4 results
- Multiply 4 floats by 4 floats → 4 results
- Compare 4 floats against 4 floats → 4 boolean results

## Why Your SoA Layout Enables SIMD

**Array of Structures (bad for SIMD):**
```c
struct Particle { float x, y, vx, vy, color, life; };
Particle particles[1000];

// Memory layout:
// [x,y,vx,vy,color,life][x,y,vx,vy,color,life][x,y...]
//  ↑ Can't load 4 x's easily - they're scattered!
```

**Structure of Arrays (perfect for SIMD!):**
```c
float pos_x[1000];
float pos_y[1000];

// Memory layout:
// pos_x: [x0,x1,x2,x3,x4,x5,x6,x7,...]
//         ↑  ↑  ↑  ↑
//         Load these 4 in one instruction!
```

## NEON Intrinsics: Your Tools

C provides intrinsics (built-in functions) that map directly to NEON instructions:

```c
#include <arm_neon.h>

// Types
float32x4_t vec;     // Vector of 4x f32

// Load/Store
vec = vld1q_f32(&pos_x[i]);        // Load 4 floats from array
vst1q_f32(&pos_x[i], vec);         // Store 4 floats to array

// Arithmetic
float32x4_t a, b, result;
result = vaddq_f32(a, b);          // result = a + b (4 adds)
result = vmulq_f32(a, b);          // result = a * b (4 multiplies)
result = vmlaq_f32(a, b, c);       // result = a + (b * c) - fused multiply-add!

// Comparisons
uint32x4_t mask = vcltq_f32(a, b); // mask = (a < b) for each element
```

## Example: Scalar vs SIMD

### Scalar Version (what you have now):
```c
for (u32 i = 0; i < count; i++) {
    pos_x[i] += vel_x[i] * dt;
}
// Iterations: 1,000,000
// Instructions: ~3 million (load, multiply, add)
```

### SIMD Version:
```c
float32x4_t dt_vec = vdupq_n_f32(dt); // Broadcast dt to all 4 lanes

for (u32 i = 0; i < count; i += 4) {
    float32x4_t pos = vld1q_f32(&pos_x[i]);  // Load 4 positions
    float32x4_t vel = vld1q_f32(&vel_x[i]);  // Load 4 velocities
    pos = vmlaq_f32(pos, vel, dt_vec);       // pos += vel * dt (4 particles!)
    vst1q_f32(&pos_x[i], pos);               // Store 4 results
}
// Iterations: 250,000 (4x fewer!)
// Instructions: ~1 million (4x fewer!)
```

## The Boundary Wrapping Challenge

Your current code has branches:
```c
if (pos_x[i] < 0) pos_x[i] += 1000.0f;
```

**SIMD solution**: Use vector select (like FCSEL but for 4 values):
```c
float32x4_t pos = vld1q_f32(&pos_x[i]);
float32x4_t zero = vdupq_n_f32(0.0f);
float32x4_t bound = vdupq_n_f32(1000.0f);

// Create masks: which positions are < 0?
uint32x4_t under_mask = vcltq_f32(pos, zero);

// Create correction vector: 1000.0f where mask is true, 0.0f where false
float32x4_t correction = vbslq_f32(under_mask, bound, zero);

// Apply correction
pos = vaddq_f32(pos, correction);
```

## Your Task

You'll transform your DoD particle system to use NEON intrinsics, processing 4 particles per iteration.

## Expected Performance

- Current DoD (scalar): ~2.15x vs OOP
- DoD with SIMD: **6-10x vs OOP** (2.15x × 3-4x SIMD gain)
- Throughput: ~500-800 million particles/sec

## Learning Resources

- ARM NEON Intrinsics Reference: https://developer.arm.com/architectures/instruction-sets/intrinsics/
- Key intrinsics you'll use:
  - `vld1q_f32()` - Load 4 floats
  - `vst1q_f32()` - Store 4 floats
  - `vmlaq_f32()` - Fused multiply-add
  - `vcltq_f32()` / `vcgtq_f32()` - Compare less/greater
  - `vbslq_f32()` - Bitwise select (vector conditional)
  - `vdupq_n_f32()` - Duplicate scalar to all lanes
