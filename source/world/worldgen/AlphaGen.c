#include <world/worldgen/AlphaGen.h>

#include <core/AlphaPort.h>
#include <core/jrandom.h>

_Static_assert(ALPHA_PORT_HEIGHT == CHUNK_HEIGHT, "AlphaPort fills whole chunks");

// Too big for the worker stack; only the chunk worker thread uses these.
static AlphaPort port;
static Block blocks[16][ALPHA_PORT_HEIGHT][16];

void Alpha_Init(AlphaGen* gen, World* world) {
	gen->world = world;
	gen->seeded = false;
}

void Alpha_Generate(WorkQueue* queue, WorkerItem item, void* this) {
	AlphaGen* gen = this;

	int64_t seed = gen->world->genSettings.seed;
	if (!gen->seeded || port.seed != seed) {
		AlphaPort_Init(&port, seed);
		gen->seeded = true;
	}

	AlphaPort_Generate(&port, item.chunk->x, item.chunk->z, blocks);
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < ALPHA_PORT_HEIGHT; y++)
			for (int z = 0; z < 16; z++) Chunk_SetBlock(item.chunk, x, y, z, blocks[x][y][z]);
}

static Block getWorldBlock(World* world, int x, int y, int z) {
	if (y < 0 || y >= CHUNK_HEIGHT) return Block_Air;
	Chunk* chunk = World_GetChunk(world, WorldToChunkCoord(x), WorldToChunkCoord(z));
	return chunk ? Chunk_GetBlock(chunk, WorldToLocalCoord(x), y, WorldToLocalCoord(z)) : Block_Air;
}

static void setWorldBlock(World* world, int x, int y, int z, Block block) {
	if (y < 0 || y >= CHUNK_HEIGHT) return;
	Chunk* chunk = World_GetChunk(world, WorldToChunkCoord(x), WorldToChunkCoord(z));
	if (chunk) Chunk_SetBlock(chunk, WorldToLocalCoord(x), y, WorldToLocalCoord(z), block);
}

// Top block a tree could stand on, or -1. Leaves are skipped so trees don't grow on other trees.
static int groundY(World* world, int x, int z) {
	for (int y = CHUNK_HEIGHT - 1; y > 0; y--) {
		Block b = getWorldBlock(world, x, y, z);
		if (b != Block_Air && b != Block_Leaves) return y;
	}
	return -1;
}

static void placeLeafLayer(World* world, JRandom* rand, int trunkX, int trunkZ, int y, int radius, bool roundTop) {
	for (int x = trunkX - radius; x <= trunkX + radius; x++) {
		for (int z = trunkZ - radius; z <= trunkZ + radius; z++) {
			bool onEdgeX = x == trunkX - radius || x == trunkX + radius;
			bool onEdgeZ = z == trunkZ - radius || z == trunkZ + radius;
			if (onEdgeX && onEdgeZ && (roundTop || jrandom_next_boolean(rand))) continue;

			if (getWorldBlock(world, x, y, z) == Block_Air) setWorldBlock(world, x, y, z, Block_Leaves);
		}
	}
}

static void placeTree(World* world, JRandom* rand, int x, int ground, int z, int height) {
	int trunkTop = ground + height - 1;
	for (int y = ground + 1; y <= trunkTop; y++) setWorldBlock(world, x, y, z, Block_Log);

	placeLeafLayer(world, rand, x, z, trunkTop - 2, 2, false);
	placeLeafLayer(world, rand, x, z, trunkTop - 1, 2, false);
	placeLeafLayer(world, rand, x, z, trunkTop, 1, false);
	placeLeafLayer(world, rand, x, z, trunkTop + 1, 1, true);
}

// Neighbors already built their meshes, so anything the tree reached needs redrawing.
static void redrawAround(World* world, int x, int z, int bottom, int top) {
	for (int cx = WorldToChunkCoord(x - 2); cx <= WorldToChunkCoord(x + 2); cx++)
		for (int cz = WorldToChunkCoord(z - 2); cz <= WorldToChunkCoord(z + 2); cz++) {
			Chunk* chunk = World_GetChunk(world, cx, cz);
			if (!chunk) continue;
			for (int cluster = bottom / CHUNK_SIZE; cluster <= top / CHUNK_SIZE && cluster < CLUSTER_PER_CHUNK; cluster++)
				Chunk_RequestGraphicsUpdate(chunk, cluster);
		}
}

void Alpha_Decorate(WorkQueue* queue, WorkerItem item, void* this) {
	AlphaGen* gen = this;
	World* world = gen->world;

	JRandom rand;
	jrandom_init(&rand, port.seed);
	int64_t a = jrandom_next_long(&rand) / 2 * 2 + 1;
	int64_t b = jrandom_next_long(&rand) / 2 * 2 + 1;
	jrandom_init(&rand, ((int64_t)item.chunk->x * a + (int64_t)item.chunk->z * b) ^ port.seed);

	// +8 centers trees on chunk corners, so they spread into neighbors that already have terrain.
	int treeX = item.chunk->x * 16 + jrandom_next_int_bound(&rand, 16) + 8;
	int treeZ = item.chunk->z * 16 + jrandom_next_int_bound(&rand, 16) + 8;
	int height = jrandom_next_int_bound(&rand, 3) + 5;

	int ground = groundY(world, treeX, treeZ);
	if (ground < 0 || getWorldBlock(world, treeX, ground, treeZ) != Block_Grass) return;
	if (ground + height + 1 >= CHUNK_HEIGHT) return;

	placeTree(world, &rand, treeX, ground, treeZ, height);
	redrawAround(world, treeX, treeZ, ground + 1, ground + height);
}
