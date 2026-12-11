#include <core/jrandom.h>

#define MULTIPLIER 0x5DEECE66DULL
#define ADDEND     0xBULL
#define MASK       ((1ULL << 48) - 1)

// Java's (int) cast of a long just keeps the low 32 bits.
// Going through uint32_t avoids signed-overflow surprises in C.
static int32_t to_jint(uint64_t v) {
    return (int32_t)(uint32_t)(v & 0xFFFFFFFFULL);
}

// protected int next(int bits) in Java
static int32_t next_bits(JRandom* r, int bits) {
    r->seed = (r->seed * MULTIPLIER + ADDEND) & MASK;
    return to_jint(r->seed >> (48 - bits));
}

void jrandom_set_seed(JRandom* r, int64_t seed) {
    r->seed = ((uint64_t)seed ^ MULTIPLIER) & MASK;
}

void jrandom_init(JRandom* r, int64_t seed) {
    jrandom_set_seed(r, seed);
}

int32_t jrandom_next_int(JRandom* r) {
    return next_bits(r, 32);
}

int32_t jrandom_next_int_bound(JRandom* r, int32_t bound) {
    if ((bound & -bound) == bound) { // power of two
        return (int32_t)(((int64_t)bound * (int64_t)next_bits(r, 31)) >> 31);
    }
    int32_t bits, val;
    do {
        bits = next_bits(r, 31);
        val = bits % bound;
        // Java relies on int overflow here. In C that's undefined behavior,
        // so do the same check in 64-bit and compare against INT32_MAX.
    } while ((int64_t)bits - val + (bound - 1) > INT32_MAX);
    return val;
}

int64_t jrandom_next_long(JRandom* r) {
    uint64_t hi = (uint64_t)(int64_t)next_bits(r, 32);
    uint64_t lo = (uint64_t)(int64_t)next_bits(r, 32);
    return (int64_t)((hi << 32) + lo);
}

double jrandom_next_double(JRandom* r) {
    uint64_t a = (uint64_t)next_bits(r, 26);
    uint64_t b = (uint64_t)next_bits(r, 27);
    return (double)((a << 27) + b) * (1.0 / (double)(1ULL << 53));
}

float jrandom_next_float(JRandom* r) {
    return (float)next_bits(r, 24) / (float)(1 << 24);
}

bool jrandom_next_boolean(JRandom* r) {
    return next_bits(r, 1) != 0;
}
