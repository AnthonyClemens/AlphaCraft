#pragma once

#include <stdbool.h>
#include <core/BlockAccess.h>

#define FAKEWORLD_MAX 16

typedef struct {
	int minX, minY, minZ;
	int sizeX, sizeY, sizeZ;
	Block blocks[FAKEWORLD_MAX * FAKEWORLD_MAX * FAKEWORLD_MAX];
} FakeWorld;

// All air. False if any size is outside 1..FAKEWORLD_MAX.
bool FakeWorld_Init(FakeWorld* world, int minX, int minY, int minZ, int sizeX, int sizeY, int sizeZ);

bool FakeWorld_Set(FakeWorld* world, int x, int y, int z, Block block);

Block FakeWorld_Get(void* ctx, int x, int y, int z);

BlockAccess FakeWorld_Access(FakeWorld* world);
