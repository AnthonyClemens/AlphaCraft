#include "unity.h"
#include <core/Vec3d.h>

void setUp(void) {}
void tearDown(void) {}

static void assertVec(double x, double y, double z, Vec3d v) {
	TEST_ASSERT_EQUAL_DOUBLE(x, v.x);
	TEST_ASSERT_EQUAL_DOUBLE(y, v.y);
	TEST_ASSERT_EQUAL_DOUBLE(z, v.z);
}

static void test_add(void) {
	assertVec(5, 7, 9, Vec3d_Add((Vec3d){1, 2, 3}, (Vec3d){4, 5, 6}));
}

static void test_add_does_not_change_inputs(void) {
	Vec3d a = {1, 2, 3};
	Vec3d_Add(a, (Vec3d){10, 10, 10});
	assertVec(1, 2, 3, a);  // passed by value, so the original is untouched
}

static void test_sub_with_negative_result(void) {
	assertVec(-3, -3, -3, Vec3d_Sub((Vec3d){1, 2, 3}, (Vec3d){4, 5, 6}));
}

static void test_scale(void) {
	assertVec(2.5, -5, 7.5, Vec3d_Scale((Vec3d){1, -2, 3}, 2.5));
}

static void test_scale_by_zero(void) {
	assertVec(0, 0, 0, Vec3d_Scale((Vec3d){1, -2, 3}, 0.0));
}

static void test_scale_by_negative_flips_direction(void) {
	assertVec(-1, 2, -3, Vec3d_Scale((Vec3d){1, -2, 3}, -1.0));
}

static void test_dot(void) {
	TEST_ASSERT_EQUAL_DOUBLE(32.0, Vec3d_Dot((Vec3d){1, 2, 3}, (Vec3d){4, 5, 6}));
}

static void test_dot_of_perpendicular_vectors_is_zero(void) {
	TEST_ASSERT_EQUAL_DOUBLE(0.0, Vec3d_Dot((Vec3d){1, 0, 0}, (Vec3d){0, 1, 0}));
}

static void test_length_3_4_5(void) {
	TEST_ASSERT_EQUAL_DOUBLE(5.0, Vec3d_Length((Vec3d){3, 4, 0}));
}

static void test_length_with_negatives(void) {
	TEST_ASSERT_EQUAL_DOUBLE(5.0, Vec3d_Length((Vec3d){-3, 0, -4}));
}

static void test_length_of_zero_vector_is_zero(void) {
	TEST_ASSERT_EQUAL_DOUBLE(0.0, Vec3d_Length((Vec3d){0, 0, 0}));
}

static void test_keeps_double_precision(void) {
	// A float would round this away. Positions far from spawn need it.
	Vec3d far = {1000000.0, 0, 0};
	Vec3d moved = Vec3d_Add(far, (Vec3d){0.001, 0, 0});
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.001, Vec3d_Sub(moved, far).x);  // float gives 0.0 here
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_add);
	RUN_TEST(test_add_does_not_change_inputs);
	RUN_TEST(test_sub_with_negative_result);
	RUN_TEST(test_scale);
	RUN_TEST(test_scale_by_zero);
	RUN_TEST(test_scale_by_negative_flips_direction);
	RUN_TEST(test_dot);
	RUN_TEST(test_dot_of_perpendicular_vectors_is_zero);
	RUN_TEST(test_length_3_4_5);
	RUN_TEST(test_length_with_negatives);
	RUN_TEST(test_length_of_zero_vector_is_zero);
	RUN_TEST(test_keeps_double_precision);
	return UNITY_END();
}