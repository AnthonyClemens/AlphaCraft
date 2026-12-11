// jmath.h - Java number behavior that C gets "wrong".
//
// Beta's quirks live in these edge cases. C and Java disagree on:
//   - int overflow: Java wraps, C calls it undefined behavior
//   - (int)someDouble out of range: Java clamps, C is undefined behavior
//   - (int)NaN: Java gives 0, C is undefined behavior
// Use these helpers in core code instead of raw casts and + on ints.
#ifndef JMATH_H
#define JMATH_H

#include <stdint.h>

// Java int addition/multiplication with wraparound.
static inline int32_t jint_add(int32_t a, int32_t b) {
    return (int32_t)((uint32_t)a + (uint32_t)b);
}
static inline int32_t jint_mul(int32_t a, int32_t b) {
    return (int32_t)((uint32_t)a * (uint32_t)b);
}

// Java's (int) cast from double: truncate toward zero, clamp, NaN -> 0.
static inline int32_t jd2i(double d) {
    if (d != d) return 0;                 // NaN
    if (d >= 2147483647.0) return INT32_MAX;
    if (d <= -2147483648.0) return INT32_MIN;
    return (int32_t)d;
}

// Classic "floor to block coordinate": (int) truncates toward zero,
// so negatives need a fix-up. Gets -0.5 -> -1, not 0.
static inline int32_t jfloor(double d) {
    int32_t i = jd2i(d);
    return d < (double)i ? i - 1 : i;
}

#endif
