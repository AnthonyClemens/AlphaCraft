#pragma once

// Port of Modern Beta's Alpha 1.1.2_01 terrain (ChunkProviderAlpha, PerlinOctaveNoise, PerlinNoise).
// Copyright (c) 2021 B3spectacled, MIT License: https://github.com/b3spectacled/modern-beta-fabric
// This is NOT clean room: it reproduces the original algorithm. See docs/CLEAN_ROOM.md.

#include <stdint.h>
#include <core/BlockId.h>

#define ALPHA_PORT_HEIGHT 128

typedef struct {
	uint8_t p[512];
	double ox, oy, oz;
} AlphaPortNoise;

typedef struct {
	int64_t seed;
	AlphaPortNoise minLimit[16], maxLimit[16], main[8], beach[4], surface[4], scale[10], depth[16], forest[8];
} AlphaPort;

void AlphaPort_Init(AlphaPort* gen, int64_t seed);

// out[x][y][z], 16 x 128 x 16.
void AlphaPort_Generate(const AlphaPort* gen, int chunkX, int chunkZ, Block out[16][ALPHA_PORT_HEIGHT][16]);