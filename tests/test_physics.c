// Expected values are current Craftus behavior, step 1/60 s.
#include "unity.h"
#include <core/Physics.h>
#include "support/FakeWorld.h"

static const double STEP = 1.0 / 60.0;

// Covers x -8..7, y 0..15, z -8..7.
static FakeWorld world;
static PlayerBody body;

void setUp(void) {
	FakeWorld_Init(&world, -8, 0, -8, 16, 16, 16);
	body = (PlayerBody){0};
}
void tearDown(void) {}

static void floorEverywhere(void) {
	for (int x = -8; x < 8; x++)
		for (int z = -8; z < 8; z++) FakeWorld_Set(&world, x, 0, z, Block_Stone);
}

static void standAt(double x, double z) {
	body.position = (Vec3d){x, 1.0, z};
	body.grounded = true;
}

static PhysicsResult step(Vec3d input) { return Physics_Step(&body, FakeWorld_Access(&world), input, STEP); }

static PhysicsResult steps(int n, Vec3d input) {
	PhysicsResult r = {0};
	for (int i = 0; i < n; i++) r = step(input);
	return r;
}

static const Vec3d NO_INPUT = {0, 0, 0};

static void test_one_step_of_falling(void) {
	body.position = (Vec3d){0.5, 10, 0.5};
	step(NO_INPUT);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, -1.0 / 3.0, body.velocity.y);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 10.0 - 1.0 / 180.0, body.position.y);
	TEST_ASSERT_FALSE(body.grounded);
}

static void test_falling_for_30_steps(void) {
	// After n steps: vy = -n/3, y drops n(n+1)/360.
	body.position = (Vec3d){0.5, 10, 0.5};
	steps(30, NO_INPUT);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, -10.0, body.velocity.y);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 10.0 - 30.0 * 31.0 / 360.0, body.position.y);
}

static void test_falling_does_not_move_sideways(void) {
	body.position = (Vec3d){0.5, 10, 0.5};
	steps(30, NO_INPUT);
	TEST_ASSERT_EQUAL_DOUBLE(0.5, body.position.x);
	TEST_ASSERT_EQUAL_DOUBLE(0.5, body.position.z);
}

static void test_fall_speed_caps_at_50(void) {
	// Would pass -50 at step 150 without the cap.
	body.position = (Vec3d){0.5, 1000, 0.5};
	steps(149, NO_INPUT);
	TEST_ASSERT_TRUE(body.velocity.y > -50.0);
	steps(51, NO_INPUT);
	TEST_ASSERT_EQUAL_DOUBLE(-50.0, body.velocity.y);
}

static void test_landing_on_the_floor(void) {
	floorEverywhere();
	body.position = (Vec3d){0.5, 3, 0.5};
	steps(120, NO_INPUT);
	TEST_ASSERT_TRUE(body.grounded);
	// No snap to floor: rests within one step (1/180) above y=1.
	TEST_ASSERT_TRUE(body.position.y >= 1.0);
	TEST_ASSERT_TRUE(body.position.y < 1.0 + 1.0 / 180.0 + 1e-9);
}

static void test_landing_zeroes_all_velocity(void) {
	// Craftus quirk: y collisions clear x/z velocity.
	floorEverywhere();
	body.position = (Vec3d){0.5, 1.2, 0.5};
	body.velocity = (Vec3d){0.5, 0, -0.5};
	steps(30, NO_INPUT);
	TEST_ASSERT_TRUE(body.grounded);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, body.velocity.x);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, body.velocity.y);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, body.velocity.z);
}

static void test_landing_clears_jumped(void) {
	floorEverywhere();
	body.position = (Vec3d){0.5, 1.5, 0.5};
	body.jumped = true;
	steps(60, NO_INPUT);
	TEST_ASSERT_FALSE(body.jumped);
}

static void test_standing_on_the_floor_stays_put(void) {
	floorEverywhere();
	standAt(0.5, 0.5);
	steps(60, NO_INPUT);
	TEST_ASSERT_EQUAL_DOUBLE(1.0, body.position.y);
	TEST_ASSERT_TRUE(body.grounded);
}

static void test_hitting_a_ceiling_stops_upward_velocity_without_grounding(void) {
	// Head at y+1.8; step 2 would reach 3.0067.
	floorEverywhere();
	FakeWorld_Set(&world, 0, 3, 0, Block_Stone);
	standAt(0.5, 0.5);
	body.velocity.y = 6.7;
	body.jumped = true;

	step(NO_INPUT);
	TEST_ASSERT_TRUE(body.velocity.y > 0.0);
	step(NO_INPUT);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, body.velocity.y);
	TEST_ASSERT_FALSE(body.grounded);
	TEST_ASSERT_TRUE(body.position.y + PLAYER_HEIGHT <= 3.0);
}

static void test_wall_stops_x_but_not_z(void) {
	// Box right edge reaches the wall at x = 1.675.
	floorEverywhere();
	for (int y = 1; y < 4; y++)
		for (int z = -8; z < 8; z++) FakeWorld_Set(&world, 2, y, z, Block_Stone);
	standAt(1.0, 0.5);

	PhysicsResult r = steps(60, (Vec3d){4, 0, 4});

	TEST_ASSERT_TRUE(body.position.x <= 1.675);
	TEST_ASSERT_TRUE(body.position.x > 1.675 - 4.0 / 60.0);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 4.5, body.position.z);
	TEST_ASSERT_TRUE(r.hitWall);
}

static void test_open_ground_is_not_a_wall(void) {
	floorEverywhere();
	standAt(0.5, 0.5);
	PhysicsResult r = step((Vec3d){4, 0, 4});
	TEST_ASSERT_FALSE(r.hitWall);
}

static void test_result_reports_attempted_position(void) {
	floorEverywhere();
	standAt(0.5, 0.5);
	PhysicsResult r = step((Vec3d){6, 0, 0});
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.5 + 6.0 / 60.0, r.attempted.x);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.5, r.attempted.z);
}

// Input 6 blocks/s moves 0.1 per step at factor 1.

static void test_walking_on_ground_is_full_speed(void) {
	floorEverywhere();
	standAt(0.5, 0.5);
	step((Vec3d){6, 0, 0});
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.6, body.position.x);
}

static void test_crouching_is_half_speed(void) {
	floorEverywhere();
	standAt(0.5, 0.5);
	body.crouching = true;
	step((Vec3d){6, 0, 0});
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.55, body.position.x);
}

static void test_falling_is_0_6_speed(void) {
	body.position = (Vec3d){0.5, 10, 0.5};
	step((Vec3d){6, 0, 0});
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.56, body.position.x);
}

static void test_after_a_jump_is_0_2_speed(void) {
	body.position = (Vec3d){0.5, 10, 0.5};
	body.jumped = true;
	step((Vec3d){6, 0, 0});
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.52, body.position.x);
}

static void test_flying_is_double_speed(void) {
	body.position = (Vec3d){0.5, 10, 0.5};
	body.flying = true;
	step((Vec3d){6, 0, 0});
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.7, body.position.x);
}

static void test_flying_does_not_fall(void) {
	body.position = (Vec3d){0.5, 5, 0.5};
	body.flying = true;
	steps(60, NO_INPUT);
	TEST_ASSERT_EQUAL_DOUBLE(5.0, body.position.y);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, body.velocity.y);
}

static void test_flying_up_uses_input_y(void) {
	body.position = (Vec3d){0.5, 5, 0.5};
	body.flying = true;
	steps(10, (Vec3d){0, 3, 0});
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 6.0, body.position.y);
}

static void test_flying_down_onto_the_floor_stops_flying(void) {
	floorEverywhere();
	body.position = (Vec3d){0.5, 1.05, 0.5};
	body.flying = true;
	step((Vec3d){0, -3, 0});
	TEST_ASSERT_TRUE(body.grounded);
	TEST_ASSERT_FALSE(body.flying);
}

// 0.95^44 = 0.1047 kept, 0.95^45 = 0.0994 snapped to 0.

static void test_friction_after_one_step(void) {
	body.position = (Vec3d){0.5, 5, 0.5};
	body.flying = true;
	body.velocity = (Vec3d){1, 0, -1};
	step(NO_INPUT);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.95, body.velocity.x);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, -0.95, body.velocity.z);
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.5 + 1.0 / 60.0, body.position.x);
}

static void test_friction_brings_a_slide_to_a_stop(void) {
	body.position = (Vec3d){0.5, 5, 0.5};
	body.flying = true;
	body.velocity = (Vec3d){1, 0, -1};

	steps(44, NO_INPUT);
	TEST_ASSERT_TRUE(body.velocity.x > 0.1);
	TEST_ASSERT_TRUE(body.velocity.z < -0.1);

	step(NO_INPUT);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, body.velocity.x);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, body.velocity.z);
}

static void ledgeAtX1(void) {
	for (int x = -8; x <= 0; x++)
		for (int z = -8; z < 8; z++) FakeWorld_Set(&world, x, 0, z, Block_Stone);
}

static void test_crouching_stops_at_a_ledge(void) {
	// Craftus quirk: edge-stop needs movement on both x and z.
	ledgeAtX1();
	standAt(0.5, 0.5);
	body.crouching = true;
	steps(120, (Vec3d){2, 0, 2});
	TEST_ASSERT_EQUAL_DOUBLE(1.0, body.position.y);
	TEST_ASSERT_TRUE(body.grounded);
	TEST_ASSERT_TRUE(body.position.x - PLAYER_COLLISIONBOX_SIZE / 2 < 1.0);
}

static void test_walking_off_a_ledge_without_crouching_falls(void) {
	ledgeAtX1();
	standAt(0.5, 0.5);
	steps(120, (Vec3d){2, 0, 2});
	TEST_ASSERT_TRUE(body.position.y < 1.0);
	TEST_ASSERT_FALSE(body.grounded);
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_one_step_of_falling);
	RUN_TEST(test_falling_for_30_steps);
	RUN_TEST(test_falling_does_not_move_sideways);
	RUN_TEST(test_fall_speed_caps_at_50);

	RUN_TEST(test_landing_on_the_floor);
	RUN_TEST(test_landing_zeroes_all_velocity);
	RUN_TEST(test_landing_clears_jumped);
	RUN_TEST(test_standing_on_the_floor_stays_put);
	RUN_TEST(test_hitting_a_ceiling_stops_upward_velocity_without_grounding);

	RUN_TEST(test_wall_stops_x_but_not_z);
	RUN_TEST(test_open_ground_is_not_a_wall);
	RUN_TEST(test_result_reports_attempted_position);

	RUN_TEST(test_walking_on_ground_is_full_speed);
	RUN_TEST(test_crouching_is_half_speed);
	RUN_TEST(test_falling_is_0_6_speed);
	RUN_TEST(test_after_a_jump_is_0_2_speed);
	RUN_TEST(test_flying_is_double_speed);

	RUN_TEST(test_flying_does_not_fall);
	RUN_TEST(test_flying_up_uses_input_y);
	RUN_TEST(test_flying_down_onto_the_floor_stops_flying);

	RUN_TEST(test_friction_after_one_step);
	RUN_TEST(test_friction_brings_a_slide_to_a_stop);

	RUN_TEST(test_crouching_stops_at_a_ledge);
	RUN_TEST(test_walking_off_a_ledge_without_crouching_falls);
	return UNITY_END();
}
