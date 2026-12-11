#include "unity.h"
#include <core/AlphaTerrain.h>
#include <string.h>

static AlphaTerrain terrain;
static Block chunk[16][ALPHA_WORLD_HEIGHT][16];
static Block other[16][ALPHA_WORLD_HEIGHT][16];

void setUp(void) { AlphaTerrain_Init(&terrain, 42); }
void tearDown(void) {}

static void store(void* ctx, int x, int y, int z, Block b) { ((Block(*)[ALPHA_WORLD_HEIGHT][16])ctx)[x][y][z] = b; }

static void fill(Block (*out)[ALPHA_WORLD_HEIGHT][16], const AlphaTerrain* t, int cx, int cz) {
	memset(out, 0xFF, sizeof(chunk));  // anything left unset shows up as 255
	AlphaTerrain_FillChunk(t, cx, cz, store, out);
}

static int topSolid(int x, int z) {
	for (int y = ALPHA_WORLD_HEIGHT - 1; y >= 0; y--)
		if (chunk[x][y][z] != Block_Air) return y;
	return -1;
}

static void test_every_block_is_written(void) {
	fill(chunk, &terrain, 3, -2);
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < ALPHA_WORLD_HEIGHT; y++)
			for (int z = 0; z < 16; z++) TEST_ASSERT_NOT_EQUAL(0xFF, chunk[x][y][z]);
}

static void test_same_seed_same_chunk(void) {
	AlphaTerrain again;
	AlphaTerrain_Init(&again, 42);
	fill(chunk, &terrain, 5, 7);
	fill(other, &again, 5, 7);
	TEST_ASSERT_EQUAL_MEMORY(chunk, other, sizeof(chunk));
}

static void test_different_seeds_differ(void) {
	AlphaTerrain b;
	AlphaTerrain_Init(&b, 43);
	fill(chunk, &terrain, 0, 0);
	fill(other, &b, 0, 0);
	TEST_ASSERT_TRUE(memcmp(chunk, other, sizeof(chunk)) != 0);
}

static void test_bedrock_floor_and_open_top(void) {
	fill(chunk, &terrain, -4, 9);
	for (int x = 0; x < 16; x++)
		for (int z = 0; z < 16; z++) {
			TEST_ASSERT_EQUAL_UINT8(Block_Bedrock, chunk[x][0][z]);
			TEST_ASSERT_EQUAL_UINT8(Block_Air, chunk[x][ALPHA_WORLD_HEIGHT - 1][z]);
		}
}

static void test_chunks_match_world_shape_so_no_seams(void) {
	int chunks[][2] = {{0, 0}, {-1, 0}, {0, -1}, {-1, -1}, {12, -30}};
	for (int c = 0; c < 5; c++) {
		fill(chunk, &terrain, chunks[c][0], chunks[c][1]);
		for (int x = 0; x < 16; x += 3)
			for (int z = 0; z < 16; z += 5)
				for (int y = 1; y < ALPHA_WORLD_HEIGHT; y++) {
					bool solid = AlphaTerrain_IsSolid(&terrain, chunks[c][0] * 16 + x, y, chunks[c][1] * 16 + z);
					TEST_ASSERT_EQUAL(solid, chunk[x][y][z] != Block_Air);
				}
	}
}

static void test_surface_layers(void) {
	for (int c = 0; c < 6; c++) {
		fill(chunk, &terrain, c * 3, -c * 2);
		for (int x = 0; x < 16; x++)
			for (int z = 0; z < 16; z++) {
				int top = topSolid(x, z);
				Block surface = chunk[x][top][z];
				TEST_ASSERT_TRUE(surface == Block_Grass || surface == Block_Sand);
				if (surface == Block_Grass && chunk[x][top - 1][z] != Block_Air)
					TEST_ASSERT_EQUAL_UINT8(Block_Dirt, chunk[x][top - 1][z]);
			}
	}
}

// Over a 12x12 chunk area (192 blocks square) Alpha terrain has all of these.
static void test_alpha_features(void) {
	int overhangs = 0, highest = 0, lowest = ALPHA_WORLD_HEIGHT;
	for (int cx = -6; cx < 6; cx++)
		for (int cz = -6; cz < 6; cz++) {
			fill(chunk, &terrain, cx, cz);
			for (int x = 0; x < 16; x++)
				for (int z = 0; z < 16; z++) {
					int top = topSolid(x, z);
					if (top > highest) highest = top;
					if (top < lowest) lowest = top;
					for (int y = top - 1; y > ALPHA_SEA_LEVEL; y--)
						if (chunk[x][y][z] == Block_Air) {
							overhangs++;
							break;
						}
				}
		}
	TEST_ASSERT_TRUE_MESSAGE(overhangs > 0, "no overhangs");
	TEST_ASSERT_TRUE_MESSAGE(highest >= ALPHA_SEA_LEVEL + 30, "no mountains");
	TEST_ASSERT_TRUE_MESSAGE(lowest < ALPHA_SEA_LEVEL, "nothing below sea level");
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_every_block_is_written);
	RUN_TEST(test_same_seed_same_chunk);
	RUN_TEST(test_different_seeds_differ);
	RUN_TEST(test_bedrock_floor_and_open_top);
	RUN_TEST(test_chunks_match_world_shape_so_no_seams);
	RUN_TEST(test_surface_layers);
	RUN_TEST(test_alpha_features);
	return UNITY_END();
}
