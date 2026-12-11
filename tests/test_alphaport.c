#include "unity.h"
#include <core/AlphaPort.h>
#include <string.h>

static AlphaPort a, b;
static Block c1[16][ALPHA_PORT_HEIGHT][16], c2[16][ALPHA_PORT_HEIGHT][16];

void setUp(void) {}
void tearDown(void) {}

static void test_deterministic(void) {
	AlphaPort_Init(&a, 42);
	AlphaPort_Init(&b, 42);
	AlphaPort_Generate(&a, 3, -5, c1);
	AlphaPort_Generate(&b, 3, -5, c2);
	TEST_ASSERT_EQUAL_MEMORY(c1, c2, sizeof(c1));
}

static void test_bedrock_floor_and_water_at_sea_level(void) {
	AlphaPort_Init(&a, 42);
	int water = 0;
	for (int cx = -20; cx < 20; cx += 4)
		for (int cz = -20; cz < 20; cz += 4) {
			AlphaPort_Generate(&a, cx, cz, c1);
			for (int x = 0; x < 16; x++)
				for (int z = 0; z < 16; z++) {
					TEST_ASSERT_EQUAL_UINT8(Block_Bedrock, c1[x][0][z]);
					TEST_ASSERT_NOT_EQUAL(Block_Water, c1[x][64][z]);  // water only below sea level
					if (c1[x][63][z] == Block_Water) water++;
				}
		}
	TEST_ASSERT_TRUE_MESSAGE(water > 0, "no oceans or lakes in a 640-block area");
}

static void test_has_grass_and_land_above_sea(void) {
	AlphaPort_Init(&a, 7);
	int grass = 0;
	for (int cx = 0; cx < 4; cx++)
		for (int cz = 0; cz < 4; cz++) {
			AlphaPort_Generate(&a, cx, cz, c1);
			for (int x = 0; x < 16; x++)
				for (int z = 0; z < 16; z++)
					for (int y = 64; y < ALPHA_PORT_HEIGHT; y++)
						if (c1[x][y][z] == Block_Grass) grass++;
		}
	TEST_ASSERT_TRUE(grass > 0);
}

static void test_caves_carve_underground(void) {
	AlphaPort_Init(&a, 42);
	int pockets = 0;
	for (int cx = -12; cx < 12; cx += 3)
		for (int cz = -12; cz < 12; cz += 3) {
			AlphaPort_Generate(&a, cx, cz, c1);
			for (int x = 0; x < 16; x++)
				for (int z = 0; z < 16; z++)
					for (int y = 1; y < 40; y++) {
						Block b = c1[x][y][z];
						if (b == Block_Air && c1[x][y + 1][z] != Block_Air) pockets++;
						if (b == Block_Lava) TEST_ASSERT_TRUE(y < 10);
					}
		}
	TEST_ASSERT_TRUE_MESSAGE(pockets > 0, "no caves below y=40");
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_deterministic);
	RUN_TEST(test_bedrock_floor_and_water_at_sea_level);
	RUN_TEST(test_has_grass_and_land_above_sea);
	RUN_TEST(test_caves_carve_underground);
	return UNITY_END();
}
