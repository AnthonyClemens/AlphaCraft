#include "unity.h"
#include <core/Clock.h>

static Clock c;

void setUp(void) { Clock_Init(&c, 50.0, 10); }  // 20 ticks/sec, max 10 per frame
void tearDown(void) {}

static void test_starts_with_nothing_banked(void) {
	TEST_ASSERT_EQUAL_INT(0, Clock_Advance(&c, 0.0));
}

static void test_49ms_is_no_tick(void) {
	TEST_ASSERT_EQUAL_INT(0, Clock_Advance(&c, 49.0));
}

static void test_50ms_is_one_tick(void) {
	TEST_ASSERT_EQUAL_INT(1, Clock_Advance(&c, 50.0));
}

static void test_150ms_is_three_ticks(void) {
	TEST_ASSERT_EQUAL_INT(3, Clock_Advance(&c, 150.0));
}

static void test_leftover_carries_to_next_frame(void) {
	TEST_ASSERT_EQUAL_INT(0, Clock_Advance(&c, 30.0));
	TEST_ASSERT_EQUAL_INT(1, Clock_Advance(&c, 30.0));  // 60ms banked -> 1 tick, 10ms left
	TEST_ASSERT_EQUAL_INT(1, Clock_Advance(&c, 40.0));  // 10 + 40 = 50
}

static void test_60fps_gives_20_ticks_per_second(void) {
	int ticks = 0;
	for (int i = 0; i < 60; i++) ticks += Clock_Advance(&c, 1000.0 / 60.0);
	TEST_ASSERT_INT_WITHIN(1, 20, ticks);
}

static void test_one_hour_at_30fps_stays_accurate(void) {
	// Long sessions: float drift would show up here, double shouldn't.
	long ticks = 0;
	for (int i = 0; i < 30 * 60 * 60; i++) ticks += Clock_Advance(&c, 1000.0 / 30.0);
	TEST_ASSERT_INT_WITHIN(1, 20 * 60 * 60, ticks);
}

static void test_lag_spike_is_capped(void) {
	TEST_ASSERT_EQUAL_INT(10, Clock_Advance(&c, 5000.0));
}

static void test_backlog_after_cap_is_dropped(void) {
	Clock_Advance(&c, 5000.0);
	TEST_ASSERT_EQUAL_INT(0, Clock_Advance(&c, 0.0));
}

static void test_reset_clears_banked_time(void) {
	Clock_Advance(&c, 40.0);
	Clock_Reset(&c);
	TEST_ASSERT_EQUAL_INT(0, Clock_Advance(&c, 40.0));
}

static void test_menu_time_does_not_flood_ticks_on_world_load(void) {
	// Regression for the old main.c bug: time banked on the world select
	// screen all ran at once when the world loaded.
	for (int i = 0; i < 30 * 60; i++) Clock_Advance(&c, 1000.0 / 60.0);  // 30s in menu
	Clock_Reset(&c);  // world loads
	TEST_ASSERT_EQUAL_INT(1, Clock_Advance(&c, 50.0));
}

static void test_negative_time_is_ignored(void) {
	// A timer hiccup should never run time backwards.
	TEST_ASSERT_EQUAL_INT(0, Clock_Advance(&c, -100.0));
	TEST_ASSERT_EQUAL_INT(1, Clock_Advance(&c, 50.0));
}

static void test_alpha_starts_at_zero(void) {
	TEST_ASSERT_EQUAL_DOUBLE(0.0, Clock_Alpha(&c));
}

static void test_alpha_is_fraction_of_next_tick(void) {
	Clock_Advance(&c, 20.0);  // 20 of 50ms banked
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.4, Clock_Alpha(&c));
}

static void test_alpha_counts_only_the_leftover_after_ticks(void) {
	TEST_ASSERT_EQUAL_INT(2, Clock_Advance(&c, 125.0));  // 2 ticks, 25ms left
	TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.5, Clock_Alpha(&c));
}

static void test_alpha_is_zero_right_after_an_exact_tick(void) {
	Clock_Advance(&c, 50.0);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, Clock_Alpha(&c));
}

static void test_alpha_resets_with_the_clock(void) {
	Clock_Advance(&c, 30.0);
	Clock_Reset(&c);
	TEST_ASSERT_EQUAL_DOUBLE(0.0, Clock_Alpha(&c));
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_starts_with_nothing_banked);
	RUN_TEST(test_49ms_is_no_tick);
	RUN_TEST(test_50ms_is_one_tick);
	RUN_TEST(test_150ms_is_three_ticks);
	RUN_TEST(test_leftover_carries_to_next_frame);
	RUN_TEST(test_60fps_gives_20_ticks_per_second);
	RUN_TEST(test_one_hour_at_30fps_stays_accurate);
	RUN_TEST(test_lag_spike_is_capped);
	RUN_TEST(test_backlog_after_cap_is_dropped);
	RUN_TEST(test_reset_clears_banked_time);
	RUN_TEST(test_menu_time_does_not_flood_ticks_on_world_load);
	RUN_TEST(test_negative_time_is_ignored);
	RUN_TEST(test_alpha_starts_at_zero);
	RUN_TEST(test_alpha_is_fraction_of_next_tick);
	RUN_TEST(test_alpha_counts_only_the_leftover_after_ticks);
	RUN_TEST(test_alpha_is_zero_right_after_an_exact_tick);
	RUN_TEST(test_alpha_resets_with_the_clock);
	return UNITY_END();
}