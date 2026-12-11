#include "FakeWorld.h"

#include <string.h>

// -1 if outside.
static int indexOf(const FakeWorld* world, int x, int y, int z) {
	int lx = x - world->minX;
	int ly = y - world->minY;
	int lz = z - world->minZ;
	if (lx < 0 || lx >= world->sizeX) return -1;
	if (ly < 0 || ly >= world->sizeY) return -1;
	if (lz < 0 || lz >= world->sizeZ) return -1;
	return lx + ly * world->sizeX + lz * world->sizeX * world->sizeY;
}

static bool validSize(int size) { return size >= 1 && size <= FAKEWORLD_MAX; }

bool FakeWorld_Init(FakeWorld* world, int minX, int minY, int minZ, int sizeX, int sizeY, int sizeZ) {
	memset(world, 0, sizeof(*world));
	if (!validSize(sizeX) || !validSize(sizeY) || !validSize(sizeZ)) return false;

	world->minX = minX;
	world->minY = minY;
	world->minZ = minZ;
	world->sizeX = sizeX;
	world->sizeY = sizeY;
	world->sizeZ = sizeZ;
	return true;
}

bool FakeWorld_Set(FakeWorld* world, int x, int y, int z, Block block) {
	int i = indexOf(world, x, y, z);
	if (i < 0) return false;
	world->blocks[i] = block;
	return true;
}

Block FakeWorld_Get(void* ctx, int x, int y, int z) {
	const FakeWorld* world = (const FakeWorld*)ctx;
	int i = indexOf(world, x, y, z);
	return i < 0 ? Block_Air : world->blocks[i];
}

BlockAccess FakeWorld_Access(FakeWorld* world) { return (BlockAccess){FakeWorld_Get, world}; }
