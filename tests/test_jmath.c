#include "unity.h"
#include <core/jmath.h>

void setUp(void) {}
void tearDown(void) {}

static void test_int_add_wraps_like_java(void) {
    // Java: Integer.MAX_VALUE + 1 == Integer.MIN_VALUE
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, jint_add(INT32_MAX, 1));
}

static void test_int_mul_wraps_like_java(void) {
    // Java: 65536 * 65536 == 0
    TEST_ASSERT_EQUAL_INT32(0, jint_mul(65536, 65536));
}

static void test_double_to_int_clamps_like_java(void) {
    TEST_ASSERT_EQUAL_INT32(INT32_MAX, jd2i(1e300));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, jd2i(-1e300));
    TEST_ASSERT_EQUAL_INT32(0, jd2i(0.0 / 0.0)); // NaN
    TEST_ASSERT_EQUAL_INT32(-2, jd2i(-2.9));     // truncates toward zero
}

static void test_floor_handles_negative_coords(void) {
    // Standing at x = -0.5 means you're in block -1, not block 0.
    TEST_ASSERT_EQUAL_INT32(-1, jfloor(-0.5));
    TEST_ASSERT_EQUAL_INT32(0, jfloor(0.5));
    TEST_ASSERT_EQUAL_INT32(-3, jfloor(-3.0));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_int_add_wraps_like_java);
    RUN_TEST(test_int_mul_wraps_like_java);
    RUN_TEST(test_double_to_int_clamps_like_java);
    RUN_TEST(test_floor_handles_negative_coords);
    return UNITY_END();
}
