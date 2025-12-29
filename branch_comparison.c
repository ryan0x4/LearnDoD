/*
 * Branch Comparison: Two ifs vs if-else
 * Compile with: gcc -O3 -S -march=native branch_comparison.c
 * Check the .s file to see actual assembly generated
 */

#include "types.h"

// Version A: Two separate if statements
void wrap_two_ifs(f32* pos) {
    if (*pos < 0) *pos += 1000.0f;
    if (*pos > 1000.0f) *pos -= 1000.0f;
}

// Version B: if-else chain
void wrap_if_else(f32* pos) {
    if (*pos < 0) *pos += 1000.0f;
    else if (*pos > 1000.0f) *pos -= 1000.0f;
}

// Version C: Branchless with boolean arithmetic
void wrap_branchless_bool(f32* pos) {
    f32 under = (*pos < 0);           // Converts to 0.0f or 1.0f
    f32 over = (*pos > 1000.0f);
    *pos = *pos + (under * 1000.0f) - (over * 1000.0f);
}

// Version D: Branchless with fmodf
#include <math.h>
void wrap_branchless_fmodf(f32* pos) {
    *pos = fmodf(*pos + 1000.0f, 1000.0f);
}
