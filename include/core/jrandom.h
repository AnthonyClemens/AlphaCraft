// jrandom.h - bit-exact clone of java.util.Random.
//
// Matching java.util.Random keeps randomness behaving like the original
// (same distributions, same edge cases). Note it does NOT by itself make
// seeds produce the same worlds as real Alpha: that would also need the
// original world gen algorithm, which a clean-room build doesn't have.
// Written from the algorithm in the public Java SE API docs (clean room safe).
//
// Pure C, no libctru: compiles on your PC for tests and on the 3DS for the game.
#ifndef JRANDOM_H
#define JRANDOM_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint64_t seed; // only the low 48 bits are used
} JRandom;

void    jrandom_init(JRandom* r, int64_t seed);     // new Random(seed)
void    jrandom_set_seed(JRandom* r, int64_t seed); // r.setSeed(seed)
int32_t jrandom_next_int(JRandom* r);               // r.nextInt()
int32_t jrandom_next_int_bound(JRandom* r, int32_t bound); // r.nextInt(bound), bound > 0
int64_t jrandom_next_long(JRandom* r);              // r.nextLong()
double  jrandom_next_double(JRandom* r);            // r.nextDouble()
float   jrandom_next_float(JRandom* r);             // r.nextFloat()
bool    jrandom_next_boolean(JRandom* r);           // r.nextBoolean()

#endif
