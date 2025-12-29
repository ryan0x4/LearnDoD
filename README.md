# Data-Oriented Design Learning Path

> **📖 See `SESSION_PROGRESS.md` for complete learning state, progress, and next steps.**

This repository contains hands-on exercises for learning Data-Oriented Design principles through performance optimization.

## Project Overview

Particle system simulation (1M particles, 60 FPS) optimized through:
- Memory layout transformation (AoS → SoA)
- Branch prediction analysis
- SIMD vectorization (ARM NEON)

**Result:** 2.36x speedup achieved

## Quick Commands

```bash
make all            # Build all benchmarks
./benchmark3        # Run complete comparison (OOP → DoD → SIMD)
./particle_dod_simd # Run SIMD implementation
```

## Documentation

- **`SESSION_PROGRESS.md`** - Learning progress, concepts, next steps (single source of truth)
- `02_BRANCH_PREDICTION.md` - Branch prediction deep dive
- `03_SIMD_VECTORIZATION.md` - NEON intrinsics reference

## To Resume Learning

Tell Claude: *"Continue DoD learning - read SESSION_PROGRESS.md and CLAUDE.md"*
