// Matrix Operations Benchmark
// Measures GFLOPS (billions of floating-point operations per second)

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "types.h"

// Copy matrix structure and functions from matrix_naive.c
typedef struct Matrix {
    u32 rows;
    u32 cols;
    f32* data;
} Matrix;

Matrix* matrix_create(u32 rows, u32 cols);
void matrix_destroy(Matrix* m);
void matrix_randomize(Matrix* m);
void matrix_zero(Matrix* m);
void matrix_multiply_naive(const Matrix* A, const Matrix* B, Matrix* C);

// ============================================================================
// Benchmarking Infrastructure
// ============================================================================

// High-resolution timer
f64 get_time_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (f64)ts.tv_sec + (f64)ts.tv_nsec / 1e9;
}

// Calculate GFLOPS for matrix multiply
// Operations: m × n × p × 2 (one multiply, one add per element)
// For square n×n matrices: n³ × 2
f64 calculate_gflops(u32 m, u32 n, u32 p, f64 seconds) {
    f64 operations = (f64)m * (f64)n * (f64)p * 2.0;
    f64 gflops = (operations / 1e9) / seconds;
    return gflops;
}

// Benchmark a single matrix multiply operation
void benchmark_multiply(const char* name,
                        void (*multiply_fn)(const Matrix*, const Matrix*, Matrix*),
                        u32 size) {
    printf("  [%4u × %4u] ", size, size);
    fflush(stdout);

    // Create matrices
    Matrix* A = matrix_create(size, size);
    Matrix* B = matrix_create(size, size);
    Matrix* C = matrix_create(size, size);

    matrix_randomize(A);
    matrix_randomize(B);

    // Warmup run (cache, branch predictor)
    multiply_fn(A, B, C);

    // Timed run
    f64 start = get_time_seconds();
    multiply_fn(A, B, C);
    f64 end = get_time_seconds();

    f64 elapsed = end - start;
    f64 gflops = calculate_gflops(size, size, size, elapsed);

    printf("%.4f s  →  %.2f GFLOPS\n", elapsed, gflops);

    // Prevent dead-code elimination (compiler optimizing away unused result)
    volatile f32 checksum = 0.0f;
    for (u32 i = 0; i < 100 && i < size * size; i++) {
        checksum += C->data[i];
    }

    matrix_destroy(A);
    matrix_destroy(B);
    matrix_destroy(C);
}

// ============================================================================
// Main Benchmark
// ============================================================================

int main(void) {
    printf("Matrix Multiply Performance Benchmark\n");
    printf("======================================\n\n");

    srand(42);  // Deterministic random values

    printf("Testing: Naive Implementation\n");
    printf("------------------------------\n");
    printf("  Size          Time      GFLOPS\n");

    // Test various sizes (exponential growth)
    u32 sizes[] = {64, 128, 256, 512, 1024};
    u32 num_sizes = sizeof(sizes) / sizeof(sizes[0]);

    for (u32 i = 0; i < num_sizes; i++) {
        benchmark_multiply("Naive", matrix_multiply_naive, sizes[i]);
    }

    printf("\n");
    printf("Reference Performance (typical hardware):\n");
    printf("  Naive (no opt):     0.5 - 2 GFLOPS\n");
    printf("  Cache blocking:     5 - 20 GFLOPS (10-20x)\n");
    printf("  + SIMD:            20 - 50 GFLOPS (2-4x more)\n");
    printf("  BLAS (production): 50 - 200+ GFLOPS\n");
    printf("\n");
    printf("Your goal: Beat the naive baseline step by step!\n");

    return 0;
}
