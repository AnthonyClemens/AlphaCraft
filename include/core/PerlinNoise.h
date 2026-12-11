#pragma once

#include <stdint.h>

// Ken Perlin's Improved Noise (2002), ported from his public reference implementation.
typedef struct {
	uint8_t p[512];  // permutation, repeated twice to skip index wrapping
} PerlinNoise;

// Permutation shuffled from a world seed with JRandom.
void PerlinNoise_Init(PerlinNoise* noise, int64_t seed);

// Perlin's own permutation table, so output matches his reference exactly.
void PerlinNoise_InitReference(PerlinNoise* noise);

// Roughly -1..1, and exactly 0 at whole-number coordinates.
double PerlinNoise_Sample(const PerlinNoise* noise, double x, double y, double z);
