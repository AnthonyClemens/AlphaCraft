#include "unity.h"
#include <core/BlockAccess.h>
#include "support/FakeWorld.h"

static FakeWorld world;
static FakeWorld other;

// Not asserted: the spy tests don't use the world.
void setUp(void) { FakeWorld_Init(&world, 0, 0, 0, 3, 3, 3); }
void tearDown(void) {}

typedef struct {
	int calls;
	int lastX, lastY, lastZ;
	Block answer;
} Spy;

static Block spyGet(void* ctx, int x, int y, int z) {
	Spy* spy = (Spy*)ctx;
	spy->calls++;
	spy->lastX = x;
	spy->lastY = y;
	spy->lastZ = z;
	return spy->answer;
}

static void test_access_calls_the_function_with_its_ctx_and_coords(void) {
	Spy spy = {.answer = Block_Glass};
	BlockAccess access = {spyGet, &spy};

	TEST_ASSERT_EQUAL_UINT8(Block_Glass, BlockAccess_Get(access, 4, -5, 6));
	TEST_ASSERT_EQUAL_INT(1, spy.calls);
	TEST_ASSERT_EQUAL_INT(4, spy.lastX);
	TEST_ASSERT_EQUAL_INT(-5, spy.lastY);
	TEST_ASSERT_EQUAL_INT(6, spy.lastZ);
}

static void test_same_function_different_ctx_gives_different_answers(void) {
	Spy a = {.answer = Block_Stone};
	Spy b = {.answer = Block_Sand};
	TEST_ASSERT_EQUAL_UINT8(Block_Stone, BlockAccess_Get((BlockAccess){spyGet, &a}, 0, 0, 0));
	TEST_ASSERT_EQUAL_UINT8(Block_Sand, BlockAccess_Get((BlockAccess){spyGet, &b}, 0, 0, 0));
	TEST_ASSERT_EQUAL_INT(1, a.calls);
	TEST_ASSERT_EQUAL_INT(1, b.calls);
}

static void test_new_world_is_all_air(void) {
	BlockAccess access = FakeWorld_Access(&world);
	for (int x = 0; x < 3; x++)
		for (int y = 0; y < 3; y++)
			for (int z = 0; z < 3; z++) TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, x, y, z));
}

static void test_set_then_read_back_through_function_pointer(void) {
	TEST_ASSERT_TRUE(FakeWorld_Set(&world, 1, 0, 2, Block_Stone));
	BlockAccess access = FakeWorld_Access(&world);
	TEST_ASSERT_EQUAL_UINT8(Block_Stone, BlockAccess_Get(access, 1, 0, 2));
}

static void test_access_wraps_fakeworld_get_and_the_world(void) {
	BlockAccess access = FakeWorld_Access(&world);
	TEST_ASSERT_TRUE(access.get == FakeWorld_Get);
	TEST_ASSERT_TRUE(access.ctx == &world);
}

static void test_set_does_not_touch_neighbors(void) {
	FakeWorld_Set(&world, 1, 1, 1, Block_Dirt);
	for (int x = 0; x < 3; x++)
		for (int y = 0; y < 3; y++)
			for (int z = 0; z < 3; z++) {
				Block expected = (x == 1 && y == 1 && z == 1) ? Block_Dirt : Block_Air;
				TEST_ASSERT_EQUAL_UINT8(expected, FakeWorld_Get(&world, x, y, z));
			}
}

static void test_set_overwrites(void) {
	FakeWorld_Set(&world, 0, 0, 0, Block_Stone);
	FakeWorld_Set(&world, 0, 0, 0, Block_Planks);
	TEST_ASSERT_EQUAL_UINT8(Block_Planks, FakeWorld_Get(&world, 0, 0, 0));
}

static void test_every_cell_is_stored_separately(void) {
	// Distinct value per cell catches swapped axes in the index math.
	for (int x = 0; x < 3; x++)
		for (int y = 0; y < 3; y++)
			for (int z = 0; z < 3; z++) FakeWorld_Set(&world, x, y, z, (Block)(1 + x + y * 3 + z * 9));

	BlockAccess access = FakeWorld_Access(&world);
	for (int x = 0; x < 3; x++)
		for (int y = 0; y < 3; y++)
			for (int z = 0; z < 3; z++)
				TEST_ASSERT_EQUAL_UINT8((Block)(1 + x + y * 3 + z * 9), BlockAccess_Get(access, x, y, z));
}

static void test_a_3x3_floor_with_a_pillar(void) {
	for (int x = 0; x < 3; x++)
		for (int z = 0; z < 3; z++) FakeWorld_Set(&world, x, 0, z, Block_Stone);
	FakeWorld_Set(&world, 1, 1, 1, Block_Log);

	BlockAccess access = FakeWorld_Access(&world);
	TEST_ASSERT_EQUAL_UINT8(Block_Stone, BlockAccess_Get(access, 0, 0, 0));
	TEST_ASSERT_EQUAL_UINT8(Block_Stone, BlockAccess_Get(access, 2, 0, 2));
	TEST_ASSERT_EQUAL_UINT8(Block_Log, BlockAccess_Get(access, 1, 1, 1));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 0, 1, 0));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 1, 2, 1));
}

static void test_reading_outside_returns_air_on_every_side(void) {
	for (int x = 0; x < 3; x++)
		for (int y = 0; y < 3; y++)
			for (int z = 0; z < 3; z++) FakeWorld_Set(&world, x, y, z, Block_Stone);

	BlockAccess access = FakeWorld_Access(&world);
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, -1, 1, 1));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 3, 1, 1));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 1, -1, 1));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 1, 3, 1));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 1, 1, -1));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 1, 1, 3));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 1000, -1000, 1000));
}

static void test_setting_outside_fails_and_changes_nothing(void) {
	TEST_ASSERT_FALSE(FakeWorld_Set(&world, 3, 0, 0, Block_Stone));
	TEST_ASSERT_FALSE(FakeWorld_Set(&world, 0, -1, 0, Block_Stone));
	TEST_ASSERT_FALSE(FakeWorld_Set(&world, 0, 0, 3, Block_Stone));
	for (int x = 0; x < 3; x++)
		for (int y = 0; y < 3; y++)
			for (int z = 0; z < 3; z++) TEST_ASSERT_EQUAL_UINT8(Block_Air, FakeWorld_Get(&world, x, y, z));
}

static void test_world_centered_on_origin(void) {
	TEST_ASSERT_TRUE(FakeWorld_Init(&world, -1, -1, -1, 3, 3, 3));
	TEST_ASSERT_TRUE(FakeWorld_Set(&world, -1, -1, -1, Block_Sand));
	TEST_ASSERT_TRUE(FakeWorld_Set(&world, 1, 1, 1, Block_Glass));

	BlockAccess access = FakeWorld_Access(&world);
	TEST_ASSERT_EQUAL_UINT8(Block_Sand, BlockAccess_Get(access, -1, -1, -1));
	TEST_ASSERT_EQUAL_UINT8(Block_Glass, BlockAccess_Get(access, 1, 1, 1));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, 0, 0, 0));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, BlockAccess_Get(access, -2, 0, 0));
	TEST_ASSERT_FALSE(FakeWorld_Set(&world, 2, 0, 0, Block_Stone));
}

static void test_world_entirely_in_negative_space(void) {
	TEST_ASSERT_TRUE(FakeWorld_Init(&world, -10, -20, -30, 3, 3, 3));
	TEST_ASSERT_TRUE(FakeWorld_Set(&world, -9, -19, -29, Block_Brick));
	TEST_ASSERT_EQUAL_UINT8(Block_Brick, FakeWorld_Get(&world, -9, -19, -29));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, FakeWorld_Get(&world, 1, 1, 1));  // where it'd be without the offset
}

static void test_non_cubic_world(void) {
	TEST_ASSERT_TRUE(FakeWorld_Init(&world, 0, 0, 0, 2, 5, 3));
	TEST_ASSERT_TRUE(FakeWorld_Set(&world, 1, 4, 2, Block_Wool));
	TEST_ASSERT_TRUE(FakeWorld_Set(&world, 0, 0, 0, Block_Bedrock));
	TEST_ASSERT_EQUAL_UINT8(Block_Wool, FakeWorld_Get(&world, 1, 4, 2));
	TEST_ASSERT_EQUAL_UINT8(Block_Bedrock, FakeWorld_Get(&world, 0, 0, 0));
	TEST_ASSERT_FALSE(FakeWorld_Set(&world, 2, 0, 0, Block_Stone));
	TEST_ASSERT_FALSE(FakeWorld_Set(&world, 0, 5, 0, Block_Stone));
}

static void test_largest_world_works_at_its_far_corner(void) {
	int m = FAKEWORLD_MAX;
	TEST_ASSERT_TRUE(FakeWorld_Init(&world, 0, 0, 0, m, m, m));
	TEST_ASSERT_TRUE(FakeWorld_Set(&world, m - 1, m - 1, m - 1, Block_Leaves));
	TEST_ASSERT_EQUAL_UINT8(Block_Leaves, FakeWorld_Get(&world, m - 1, m - 1, m - 1));
}

static void test_init_rejects_bad_sizes(void) {
	TEST_ASSERT_FALSE(FakeWorld_Init(&other, 0, 0, 0, 0, 3, 3));
	TEST_ASSERT_FALSE(FakeWorld_Init(&other, 0, 0, 0, 3, -1, 3));
	TEST_ASSERT_FALSE(FakeWorld_Init(&other, 0, 0, 0, 3, 3, FAKEWORLD_MAX + 1));
}

static void test_init_clears_an_old_world(void) {
	FakeWorld_Set(&world, 1, 1, 1, Block_Stone);
	TEST_ASSERT_TRUE(FakeWorld_Init(&world, 0, 0, 0, 3, 3, 3));
	TEST_ASSERT_EQUAL_UINT8(Block_Air, FakeWorld_Get(&world, 1, 1, 1));
}

static void test_two_worlds_do_not_share_blocks(void) {
	TEST_ASSERT_TRUE(FakeWorld_Init(&other, 0, 0, 0, 3, 3, 3));
	FakeWorld_Set(&world, 0, 0, 0, Block_Stone);
	FakeWorld_Set(&other, 0, 0, 0, Block_Dirt);

	TEST_ASSERT_EQUAL_UINT8(Block_Stone, BlockAccess_Get(FakeWorld_Access(&world), 0, 0, 0));
	TEST_ASSERT_EQUAL_UINT8(Block_Dirt, BlockAccess_Get(FakeWorld_Access(&other), 0, 0, 0));
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_access_calls_the_function_with_its_ctx_and_coords);
	RUN_TEST(test_same_function_different_ctx_gives_different_answers);

	RUN_TEST(test_new_world_is_all_air);
	RUN_TEST(test_set_then_read_back_through_function_pointer);
	RUN_TEST(test_access_wraps_fakeworld_get_and_the_world);
	RUN_TEST(test_set_does_not_touch_neighbors);
	RUN_TEST(test_set_overwrites);
	RUN_TEST(test_every_cell_is_stored_separately);
	RUN_TEST(test_a_3x3_floor_with_a_pillar);

	RUN_TEST(test_reading_outside_returns_air_on_every_side);
	RUN_TEST(test_setting_outside_fails_and_changes_nothing);

	RUN_TEST(test_world_centered_on_origin);
	RUN_TEST(test_world_entirely_in_negative_space);

	RUN_TEST(test_non_cubic_world);
	RUN_TEST(test_largest_world_works_at_its_far_corner);
	RUN_TEST(test_init_rejects_bad_sizes);
	RUN_TEST(test_init_clears_an_old_world);

	RUN_TEST(test_two_worlds_do_not_share_blocks);
	return UNITY_END();
}
