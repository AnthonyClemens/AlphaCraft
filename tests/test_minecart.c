// Minecart behavior specs, written BEFORE any minecart code exists.
//
// Each test is ignored until docs/specs/minecart-boosters.md has the
// a1.1.2_01 numbers (from public sources, see docs/CLEAN_ROOM.md).
// TDD loop: fill in a spec value -> un-ignore the test -> watch it fail
// -> write just enough minecart.c to make it pass -> refactor.
#include "unity.h"
// #include "minecart.h"   // doesn't exist yet. That's the point.

void setUp(void) {}
void tearDown(void) {}

static void test_lone_cart_on_flat_track_slows_to_a_stop(void) {
    TEST_IGNORE_MESSAGE("Spec M1: ticks/distance to stop after a push");
    // Given a cart on flat track moving at its push speed
    // When the world ticks until velocity is ~0
    // Then distance travelled == spec distance (+/- tolerance)
}

static void test_two_touching_carts_gain_speed_when_one_is_pushed(void) {
    TEST_IGNORE_MESSAGE("Spec M2: the booster quirk itself");
    // Given two empty carts touching on flat track
    // When the player pushes the back cart
    // Then the front cart leaves faster than a single pushed cart would
}

static void test_booster_cart_can_exceed_normal_max_speed(void) {
    TEST_IGNORE_MESSAGE("Spec M3: top speed from a classic booster");
    // Given a ridden cart passing a parked booster cart
    // When they collide
    // Then ridden cart speed > single-cart max speed
}

static void test_carts_on_slope_keep_boost(void) {
    TEST_IGNORE_MESSAGE("Spec M4: does a boosted cart lose speed going uphill?");
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_lone_cart_on_flat_track_slows_to_a_stop);
    RUN_TEST(test_two_touching_carts_gain_speed_when_one_is_pushed);
    RUN_TEST(test_booster_cart_can_exceed_normal_max_speed);
    RUN_TEST(test_carts_on_slope_keep_boost);
    return UNITY_END();
}
