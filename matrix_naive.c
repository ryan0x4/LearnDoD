// Matrix Operations Library - Naive Baseline
// Phase 1: Establish baseline performance with straightforward implementation

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "types.h"

// Matrix Structure - DoD Layout
// Using contiguous row-major layout (not AoS!)
// All elements in one array for cache-friendly sequential access
typedef struct Matrix {
    u32 rows;
    u32 cols;
    f32* data;  // Contiguous array: row0, row1, row2, ...
} Matrix;

// ============================================================================
// Matrix Lifecycle Functions
// ============================================================================

// Allocate matrix with aligned memory (16-byte for NEON)
Matrix* matrix_create(u32 rows, u32 cols) {
    Matrix* m = (Matrix*)malloc(sizeof(Matrix));
    m->rows = rows;
    m->cols = cols;

    // Allocate aligned memory for potential SIMD use later
    posix_memalign((void**)&m->data, 16, rows * cols * sizeof(f32));

    return m;
}

// Free matrix memory
void matrix_destroy(Matrix* m) {
    if (m) {
        free(m->data);
        free(m);
    }
}

// Access element at (row, col)
// Inline for zero overhead
static inline f32 matrix_get(const Matrix* m, u32 row, u32 col) {
    return m->data[row * m->cols + col];
}

// Set element at (row, col)
static inline void matrix_set(Matrix* m, u32 row, u32 col, f32 value) {
    m->data[row * m->cols + col] = value;
}

// ============================================================================
// Matrix Initialization
// ============================================================================

// Fill matrix with random values [0.0, 1.0]
void matrix_randomize(Matrix* m) {
    for (u32 i = 0; i < m->rows * m->cols; i++) {
        m->data[i] = (f32)rand() / (f32)RAND_MAX;
    }
}

// Fill matrix with zeros
void matrix_zero(Matrix* m) {
    memset(m->data, 0, m->rows * m->cols * sizeof(f32));
}

// Fill matrix with identity values (1 on diagonal, 0 elsewhere)
void matrix_identity(Matrix* m) {
    matrix_zero(m);
    u32 size = m->rows < m->cols ? m->rows : m->cols;
    for (u32 i = 0; i < size; i++) {
        matrix_set(m, i, i, 1.0f);
    }
}

// ============================================================================
// Matrix Operations - NAIVE IMPLEMENTATION
// ============================================================================

// Matrix Multiply: C = A × B
// A: [m × n], B: [n × p], C: [m × p]
//
// For each element C[i][j]:
//   C[i][j] = sum(A[i][k] * B[k][j]) for k = 0 to n-1
//
// Memory access pattern (naive):
// - A[i][k]: row-wise access (good! sequential)
// - B[k][j]: column-wise access (BAD! strided, cache misses)
// - C[i][j]: written once per inner loop completion
//
// This naive version will be SLOW due to B's access pattern.
// We'll measure this, then optimize!
void matrix_multiply_naive(const Matrix* A, const Matrix* B, Matrix* C) {
    // Dimension validation
    if (A->cols != B->rows) {
        fprintf(stderr, "Matrix dimension mismatch: A cols=%u, B rows=%u\n",
                A->cols, B->rows);
        return;
    }
    if (C->rows != A->rows || C->cols != B->cols) {
        fprintf(stderr, "Result matrix wrong size: expected [%u×%u], got [%u×%u]\n",
                A->rows, B->cols, C->rows, C->cols);
        return;
    }

    // Zero out result matrix
    matrix_zero(C);

    // TODO(human): Implement the triple-loop matrix multiplication
    // For each row i in A (0 to A->rows-1):
    //   For each col j in B (0 to B->cols-1):
    //     For each k (0 to A->cols-1):
    //       C[i][j] += A[i][k] * B[k][j]
    //
    // Use matrix_get() and matrix_set() to access elements
    // Or directly access via: A->data[i * A->cols + k]
    //
    // This is the NAIVE version - don't optimize yet!
    // We need the baseline to measure improvements against.
}

// ============================================================================
// Utility Functions
// ============================================================================

// Print matrix (for small matrices only!)
void matrix_print(const Matrix* m, const char* name) {
    printf("%s [%u × %u]:\n", name, m->rows, m->cols);

    // Only print small matrices
    if (m->rows > 10 || m->cols > 10) {
        printf("  (too large to print, showing corner)\n");
        for (u32 i = 0; i < 3 && i < m->rows; i++) {
            printf("  ");
            for (u32 j = 0; j < 3 && j < m->cols; j++) {
                printf("%.3f ", matrix_get(m, i, j));
            }
            printf("...\n");
        }
        printf("  ...\n");
    } else {
        for (u32 i = 0; i < m->rows; i++) {
            printf("  ");
            for (u32 j = 0; j < m->cols; j++) {
                printf("%.3f ", matrix_get(m, i, j));
            }
            printf("\n");
        }
    }
}

// Check if two matrices are approximately equal (for testing)
int matrix_equals(const Matrix* A, const Matrix* B, f32 epsilon) {
    if (A->rows != B->rows || A->cols != B->cols) return 0;

    for (u32 i = 0; i < A->rows * A->cols; i++) {
        f32 diff = A->data[i] - B->data[i];
        if (diff < 0) diff = -diff;  // abs
        if (diff > epsilon) return 0;
    }
    return 1;
}

// ============================================================================
// Testing and Demo
// ============================================================================

int main(void) {
    printf("Matrix Operations Library - Naive Implementation\n");
    printf("================================================\n\n");

    // Test with small matrices first
    printf("Test 1: Small matrix multiply (3×3)\n");
    Matrix* A = matrix_create(3, 3);
    Matrix* B = matrix_create(3, 3);
    Matrix* C = matrix_create(3, 3);

    // Fill with simple values for manual verification
    for (u32 i = 0; i < 9; i++) {
        A->data[i] = (f32)(i + 1);
        B->data[i] = (f32)(i + 1);
    }

    matrix_print(A, "A");
    matrix_print(B, "B");

    matrix_multiply_naive(A, B, C);

    matrix_print(C, "C = A × B");
    printf("\n");

    // Expected result for reference:
    // A × B where A = B = [1,2,3; 4,5,6; 7,8,9]
    // C[0][0] = 1*1 + 2*4 + 3*7 = 1+8+21 = 30
    // C[0][1] = 1*2 + 2*5 + 3*8 = 2+10+24 = 36
    // (You can verify your implementation matches this!)

    matrix_destroy(A);
    matrix_destroy(B);
    matrix_destroy(C);

    printf("✓ Small test complete\n");
    printf("Run ./benchmark_matrix for performance testing\n");

    return 0;
}
