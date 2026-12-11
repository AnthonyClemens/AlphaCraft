// Text hashes come from Java's String.hashCode.
#include "unity.h"
#include <core/Seed.h>

void setUp(void) {}
void tearDown(void) {}

static int64_t seedOf(const char* text) {
	int64_t seed = 0;
	TEST_ASSERT_TRUE(Seed_FromText(text, &seed));
	return seed;
}

static void test_numbers_are_used_as_is(void) {
	TEST_ASSERT_EQUAL_INT64(42, seedOf("42"));
	TEST_ASSERT_EQUAL_INT64(-123, seedOf("-123"));
	TEST_ASSERT_EQUAL_INT64(0, seedOf("0"));
	TEST_ASSERT_EQUAL_INT64(INT64_MAX, seedOf("9223372036854775807"));
}

static void test_text_uses_java_hashcode(void) {
	TEST_ASSERT_EQUAL_INT64(99162322, seedOf("hello"));
	TEST_ASSERT_EQUAL_INT64(754698114, seedOf("AlphaCraft"));
	TEST_ASSERT_EQUAL_INT64(1772835215, seedOf("Glacier"));
}

static void test_number_followed_by_text_is_text(void) {
	TEST_ASSERT_EQUAL_INT64(1450620144, seedOf("123abc"));
}

static void test_out_of_range_number_is_text(void) {
	int64_t seed = 0;
	TEST_ASSERT_TRUE(Seed_FromText("99999999999999999999", &seed));
	TEST_ASSERT_TRUE(seed >= INT32_MIN && seed <= INT32_MAX);
}

static void test_blank_means_random(void) {
	int64_t seed = 7;
	TEST_ASSERT_FALSE(Seed_FromText("", &seed));
	TEST_ASSERT_FALSE(Seed_FromText("   ", &seed));
	TEST_ASSERT_FALSE(Seed_FromText(0, &seed));
	TEST_ASSERT_EQUAL_INT64(7, seed);
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_numbers_are_used_as_is);
	RUN_TEST(test_text_uses_java_hashcode);
	RUN_TEST(test_number_followed_by_text_is_text);
	RUN_TEST(test_out_of_range_number_is_text);
	RUN_TEST(test_blank_means_random);
	return UNITY_END();
}
