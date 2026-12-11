#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <core/BlockId.h>
#include <core/PerlinNoise.h>

#define ALPHA_WORLD_HEIGHT 128
#define ALPHA_SEA_LEVEL 64
#define ALPHA_DENSITY_OCTAVES 4

typedef struct {
	int64_t seed;
	PerlinNoise density[ALPHA_DENSITY_OCTAVES];
	PerlinNoise baseHeight;
	PerlinNoise roughness;
} AlphaTerrain;

// x, z are 0..15 within the chunk.
typedef void (*AlphaSetBlockFn)(void* ctx, int x, int y, int z, Block block);

void AlphaTerrain_Init(AlphaTerrain* terrain, int64_t seed);

// Stone/air shape before surface layers. Same answer FillChunk uses, so chunks join seamlessly.
bool AlphaTerrain_IsSolid(const AlphaTerrain* terrain, int x, int y, int z);

// Writes every block of the 16 x 128 x 16 chunk, air included.
void AlphaTerrain_FillChunk(const AlphaTerrain* terrain, int chunkX, int chunkZ, AlphaSetBlockFn set, void* ctx);
