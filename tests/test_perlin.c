// Expected values come from running Ken Perlin's Java ImprovedNoise.
#include "unity.h"
#include <core/PerlinNoise.h>

static PerlinNoise ref;

void setUp(void) { PerlinNoise_InitReference(&ref); }
void tearDown(void) {}

static void assertIsPermutation(const PerlinNoise* n) {
	int seen[256] = {0};
	for (int i = 0; i < 256; i++) seen[n->p[i]]++;
	for (int i = 0; i < 256; i++) TEST_ASSERT_EQUAL_INT_MESSAGE(1, seen[i], "value missing or repeated");
	for (int i = 0; i < 256; i++) TEST_ASSERT_EQUAL_UINT8(n->p[i], n->p[i + 256]);
}

static void test_reference_table_is_a_permutation(void) { assertIsPermutation(&ref); }

static void test_matches_perlin_java(void) {
	TEST_ASSERT_EQUAL_DOUBLE(0.13691995878400012, PerlinNoise_Sample(&ref, 3.14, 42, 7));
	TEST_ASSERT_EQUAL_DOUBLE(-0.25, PerlinNoise_Sample(&ref, 0.5, 0.5, 0.5));
	TEST_ASSERT_EQUAL_DOUBLE(0.40050268173217773, PerlinNoise_Sample(&ref, -1.25, 2.75, -3.5));
	TEST_ASSERT_EQUAL_DOUBLE(-0.2715040343608347, PerlinNoise_Sample(&ref, 12.3, -45.6, 78.9));
	TEST_ASSERT_EQUAL_DOUBLE(-0.3339965430433651, PerlinNoise_Sample(&ref, 1000.123, -2000.456, 0.789));
	TEST_ASSERT_EQUAL_DOUBLE(-0.001000019930072479, PerlinNoise_Sample(&ref, -0.001, 0.001, 0));
}

static void test_zero_at_whole_numbers(void) {
	for (int x = -3; x <= 3; x++)
		for (int y = -3; y <= 3; y++)
			for (int z = -3; z <= 3; z++) TEST_ASSERT_EQUAL_DOUBLE(0.0, PerlinNoise_Sample(&ref, x, y, z));
}

static void test_stays_in_range(void) {
	for (int i = 0; i < 20000; i++) {
		double x = i * 0.137 - 1000, y = i * 0.071 - 500, z = i * 0.293 - 2000;
		double n = PerlinNoise_Sample(&ref, x, y, z);
		TEST_ASSERT_TRUE(n >= -1.0 && n <= 1.0);
	}
}

static void test_continuous_across_zero(void) {
	double a = PerlinNoise_Sample(&ref, -1e-6, 0.3, 0.7);
	double b = PerlinNoise_Sample(&ref, 1e-6, 0.3, 0.7);
	TEST_ASSERT_DOUBLE_WITHIN(1e-4, a, b);
}

static void test_seeded_table_is_a_permutation(void) {
	PerlinNoise n;
	PerlinNoise_Init(&n, 12345);
	assertIsPermutation(&n);
}

static void test_same_seed_same_noise(void) {
	PerlinNoise a, b;
	PerlinNoise_Init(&a, 42);
	PerlinNoise_Init(&b, 42);
	for (int i = 0; i < 100; i++) {
		double x = i * 0.37, y = i * -0.21, z = i * 0.53;
		TEST_ASSERT_EQUAL_DOUBLE(PerlinNoise_Sample(&a, x, y, z), PerlinNoise_Sample(&b, x, y, z));
	}
}

static void test_different_seeds_differ(void) {
	PerlinNoise a, b;
	PerlinNoise_Init(&a, 1);
	PerlinNoise_Init(&b, 2);
	int different = 0;
	for (int i = 0; i < 100; i++) {
		double x = i * 0.37 + 0.5, y = i * -0.21 + 0.5, z = i * 0.53 + 0.5;
		if (PerlinNoise_Sample(&a, x, y, z) != PerlinNoise_Sample(&b, x, y, z)) different++;
	}
	TEST_ASSERT_TRUE(different > 90);
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_reference_table_is_a_permutation);
	RUN_TEST(test_matches_perlin_java);
	RUN_TEST(test_zero_at_whole_numbers);
	RUN_TEST(test_stays_in_range);
	RUN_TEST(test_continuous_across_zero);
	RUN_TEST(test_seeded_table_is_a_permutation);
	RUN_TEST(test_same_seed_same_noise);
	RUN_TEST(test_different_seeds_differ);
	return UNITY_END();
}
