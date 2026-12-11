#include "unity.h"
#include <core/BlockId.h>

void setUp(void) {}
void tearDown(void) {}

static void test_ids_match_minecraft(void) {
	TEST_ASSERT_EQUAL_INT(0, Block_Air);
	TEST_ASSERT_EQUAL_INT(1, Block_Stone);
	TEST_ASSERT_EQUAL_INT(2, Block_Grass);
	TEST_ASSERT_EQUAL_INT(3, Block_Dirt);
	TEST_ASSERT_EQUAL_INT(4, Block_Cobblestone);
	TEST_ASSERT_EQUAL_INT(5, Block_Planks);
	TEST_ASSERT_EQUAL_INT(7, Block_Bedrock);
	TEST_ASSERT_EQUAL_INT(12, Block_Sand);
	TEST_ASSERT_EQUAL_INT(17, Block_Log);
	TEST_ASSERT_EQUAL_INT(18, Block_Leaves);
	TEST_ASSERT_EQUAL_INT(20, Block_Glass);
	TEST_ASSERT_EQUAL_INT(35, Block_Wool);
	TEST_ASSERT_EQUAL_INT(45, Block_Brick);
	TEST_ASSERT_EQUAL_INT(6, Block_Sapling);
	TEST_ASSERT_EQUAL_INT(9, Block_Water);
	TEST_ASSERT_EQUAL_INT(11, Block_Lava);
	TEST_ASSERT_EQUAL_INT(13, Block_Gravel);
	TEST_ASSERT_EQUAL_INT(37, Block_Dandelion);
	TEST_ASSERT_EQUAL_INT(50, Block_Torch);
	TEST_ASSERT_EQUAL_INT(54, Block_Chest);
	TEST_ASSERT_EQUAL_INT(58, Block_CraftingTable);
	TEST_ASSERT_EQUAL_INT(61, Block_Furnace);
	TEST_ASSERT_EQUAL_INT(66, Block_Rail);
	TEST_ASSERT_EQUAL_INT(76, Block_RedstoneTorch);
	TEST_ASSERT_EQUAL_INT(85, Block_Fence);
}

static void test_every_id_fits_in_a_block(void) {
	TEST_ASSERT_EQUAL_INT(1, sizeof(Block));
	TEST_ASSERT_EQUAL_INT(256, BLOCK_ID_LIMIT);
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_ids_match_minecraft);
	RUN_TEST(test_every_id_fits_in_a_block);
	return UNITY_END();
}
