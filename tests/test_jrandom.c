// Golden values come from running real java.util.Random on a JDK.
// If these pass, seeds will produce the same random sequences as Beta.
#include "unity.h"
#include <core/jrandom.h>

static JRandom r;

void setUp(void) {}    // like JUnit @BeforeEach
void tearDown(void) {} // like JUnit @AfterEach

static void test_seed0_matches_java(void) {
    jrandom_init(&r, 0);
    TEST_ASSERT_EQUAL_INT32(-1155484576, jrandom_next_int(&r));
    TEST_ASSERT_EQUAL_INT32(13, jrandom_next_int_bound(&r, 16));
    TEST_ASSERT_EQUAL_INT64(4437113781045784766LL, jrandom_next_long(&r));
    TEST_ASSERT_EQUAL_DOUBLE(0.6374174253501083, jrandom_next_double(&r));
    TEST_ASSERT_EQUAL_FLOAT(0.550437f, jrandom_next_float(&r));
    TEST_ASSERT_FALSE(jrandom_next_boolean(&r));
    TEST_ASSERT_EQUAL_INT32(9, jrandom_next_int_bound(&r, 10));
}

static void test_seed42_matches_java(void) {
    jrandom_init(&r, 42);
    TEST_ASSERT_EQUAL_INT32(-1170105035, jrandom_next_int(&r));
    TEST_ASSERT_EQUAL_INT32(0, jrandom_next_int_bound(&r, 16));
    TEST_ASSERT_EQUAL_INT64(-5843495416241995736LL, jrandom_next_long(&r));
    TEST_ASSERT_EQUAL_DOUBLE(0.30871945533265976, jrandom_next_double(&r));
    TEST_ASSERT_EQUAL_FLOAT(0.27707845f, jrandom_next_float(&r));
    TEST_ASSERT_TRUE(jrandom_next_boolean(&r));
    TEST_ASSERT_EQUAL_INT32(9, jrandom_next_int_bound(&r, 10));
}

static void test_negative_seed_matches_java(void) {
    jrandom_init(&r, -1);
    TEST_ASSERT_EQUAL_INT32(1155099827, jrandom_next_int(&r));
    TEST_ASSERT_EQUAL_INT32(7, jrandom_next_int_bound(&r, 16));
    TEST_ASSERT_EQUAL_INT64(226341162490527646LL, jrandom_next_long(&r));
    TEST_ASSERT_EQUAL_DOUBLE(0.6620844841121951, jrandom_next_double(&r));
    TEST_ASSERT_EQUAL_FLOAT(0.41643828f, jrandom_next_float(&r));
    TEST_ASSERT_FALSE(jrandom_next_boolean(&r));
    TEST_ASSERT_EQUAL_INT32(5, jrandom_next_int_bound(&r, 10));
}

static void test_large_seed_matches_java(void) {
    jrandom_init(&r, 123456789);
    TEST_ASSERT_EQUAL_INT32(-1442945365, jrandom_next_int(&r));
    TEST_ASSERT_EQUAL_INT32(12, jrandom_next_int_bound(&r, 16));
    TEST_ASSERT_EQUAL_INT64(8429272609719263920LL, jrandom_next_long(&r));
    TEST_ASSERT_EQUAL_DOUBLE(0.39050647939140426, jrandom_next_double(&r));
    TEST_ASSERT_EQUAL_FLOAT(0.8933411f, jrandom_next_float(&r));
    TEST_ASSERT_FALSE(jrandom_next_boolean(&r));
    TEST_ASSERT_EQUAL_INT32(7, jrandom_next_int_bound(&r, 10));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_seed0_matches_java);
    RUN_TEST(test_seed42_matches_java);
    RUN_TEST(test_negative_seed_matches_java);
    RUN_TEST(test_large_seed_matches_java);
    return UNITY_END();
}
