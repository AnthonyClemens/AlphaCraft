#include "unity.h"
#include <core/AABB.h>

void setUp(void) {}
void tearDown(void) {}

static void assertBox(double minX, double minY, double minZ, double maxX, double maxY, double maxZ, AABB b) {
	TEST_ASSERT_EQUAL_DOUBLE(minX, b.min.x);
	TEST_ASSERT_EQUAL_DOUBLE(minY, b.min.y);
	TEST_ASSERT_EQUAL_DOUBLE(minZ, b.min.z);
	TEST_ASSERT_EQUAL_DOUBLE(maxX, b.max.x);
	TEST_ASSERT_EQUAL_DOUBLE(maxY, b.max.y);
	TEST_ASSERT_EQUAL_DOUBLE(maxZ, b.max.z);
}

static void assertIntersects(bool expected, AABB a, AABB b) {
	TEST_ASSERT_EQUAL_MESSAGE(expected, AABB_Intersects(a, b), "a vs b");
	TEST_ASSERT_EQUAL_MESSAGE(expected, AABB_Intersects(b, a), "b vs a");
}

static AABB unit(void) { return AABB_Make(0, 0, 0, 1, 1, 1); }

static void test_make_stores_corners(void) {
	assertBox(1, 2, 3, 4, 5, 6, AABB_Make(1, 2, 3, 4, 5, 6));
}

static void test_overlapping_boxes_intersect(void) {
	assertIntersects(true, unit(), AABB_Make(0.5, 0.5, 0.5, 1.5, 1.5, 1.5));
}

static void test_box_intersects_itself(void) {
	assertIntersects(true, unit(), unit());
}

static void test_box_fully_inside_another_intersects(void) {
	assertIntersects(true, AABB_Make(0, 0, 0, 10, 10, 10), AABB_Make(4, 4, 4, 5, 5, 5));
}

static void test_tiny_overlap_still_intersects(void) {
	assertIntersects(true, unit(), AABB_Make(0.999, 0, 0, 2, 1, 1));
}

static void test_cross_shape_intersects(void) {
	assertIntersects(true, AABB_Make(-5, 0, 0, 5, 1, 1), AABB_Make(0, 0, -5, 1, 1, 5));
}

static void test_touching_on_x_face_does_not_intersect(void) {
	assertIntersects(false, unit(), AABB_Make(1, 0, 0, 2, 1, 1));
}

static void test_touching_on_y_face_does_not_intersect(void) {
	assertIntersects(false, unit(), AABB_Make(0.2, 1, 0.2, 0.8, 2.8, 0.8));
}

static void test_touching_on_z_face_does_not_intersect(void) {
	assertIntersects(false, unit(), AABB_Make(0, 0, 1, 1, 1, 2));
}

static void test_touching_on_edge_does_not_intersect(void) {
	assertIntersects(false, unit(), AABB_Make(1, 1, 0, 2, 2, 1));
}

static void test_touching_at_corner_does_not_intersect(void) {
	assertIntersects(false, unit(), AABB_Make(1, 1, 1, 2, 2, 2));
}

static void test_separated_on_x_does_not_intersect(void) {
	assertIntersects(false, unit(), AABB_Make(2, 0, 0, 3, 1, 1));
}

static void test_separated_on_y_does_not_intersect(void) {
	assertIntersects(false, unit(), AABB_Make(0, 5, 0, 1, 6, 1));
}

static void test_separated_on_z_does_not_intersect(void) {
	assertIntersects(false, unit(), AABB_Make(0, 0, -3, 1, 1, -2));
}

static void test_overlap_on_two_axes_is_not_enough(void) {
	// Overlaps on x and y only.
	assertIntersects(false, AABB_Make(0, 0, 0, 2, 2, 1), AABB_Make(0, 0, 1.5, 2, 2, 3));
}

static void test_negative_boxes_overlap(void) {
	assertIntersects(true, AABB_Make(-3, -3, -3, -1, -1, -1), AABB_Make(-2, -2, -2, 0, 0, 0));
}

static void test_negative_boxes_touching_do_not_intersect(void) {
	assertIntersects(false, AABB_Make(-2, -1, -1, -1, 0, 0), AABB_Make(-1, -1, -1, 0, 0, 0));
}

static void test_negative_boxes_separated(void) {
	assertIntersects(false, AABB_Make(-10, -10, -10, -9, -9, -9), AABB_Make(-2, -2, -2, -1, -1, -1));
}

static void test_box_spanning_zero_overlaps_negative_box(void) {
	assertIntersects(true, AABB_Make(-0.5, -0.5, -0.5, 0.5, 0.5, 0.5), AABB_Make(-1, -1, -1, 0, 0, 0));
}

static void test_box_touching_origin_from_negative_side_does_not_intersect(void) {
	// -1/0 boundary, where floor bugs show up.
	assertIntersects(false, AABB_Make(-1, 0, 0, 0, 1, 1), unit());
}

static void test_offset_moves_both_corners(void) {
	assertBox(2, 3, 4, 3, 4, 5, AABB_Offset(unit(), (Vec3d){2, 3, 4}));
}

static void test_offset_negative(void) {
	assertBox(-1.5, -2, 0, -0.5, -1, 1, AABB_Offset(unit(), (Vec3d){-1.5, -2, 0}));
}

static void test_offset_by_zero_is_unchanged(void) {
	assertBox(0, 0, 0, 1, 1, 1, AABB_Offset(unit(), (Vec3d){0, 0, 0}));
}

static void test_offset_does_not_change_input(void) {
	AABB box = unit();
	AABB_Offset(box, (Vec3d){5, 5, 5});
	assertBox(0, 0, 0, 1, 1, 1, box);
}

static void test_offset_into_neighbor_makes_it_intersect(void) {
	AABB neighbor = AABB_Make(1, 0, 0, 2, 1, 1);
	assertIntersects(false, unit(), neighbor);
	assertIntersects(true, AABB_Offset(unit(), (Vec3d){0.1, 0, 0}), neighbor);
}

static void test_expand_grows_both_sides(void) {
	assertBox(-1, -1, -1, 2, 2, 2, AABB_Expand(unit(), (Vec3d){1, 1, 1}));
}

static void test_expand_each_axis_separately(void) {
	assertBox(-0.5, -2, 0, 1.5, 3, 1, AABB_Expand(unit(), (Vec3d){0.5, 2, 0}));
}

static void test_expand_negative_shrinks(void) {
	assertBox(1, 1, 1, 3, 3, 3, AABB_Expand(AABB_Make(0, 0, 0, 4, 4, 4), (Vec3d){-1, -1, -1}));
}

static void test_expand_box_with_negative_coordinates(void) {
	assertBox(-4, -3, -2, 0, 1, 2, AABB_Expand(AABB_Make(-3, -2, -1, -1, 0, 1), (Vec3d){1, 1, 1}));
}

static void test_expand_does_not_change_input(void) {
	AABB box = unit();
	AABB_Expand(box, (Vec3d){5, 5, 5});
	assertBox(0, 0, 0, 1, 1, 1, box);
}

static void test_expand_makes_touching_neighbor_intersect(void) {
	AABB neighbor = AABB_Make(1, 0, 0, 2, 1, 1);
	assertIntersects(false, unit(), neighbor);
	assertIntersects(true, AABB_Expand(unit(), (Vec3d){0.01, 0, 0}), neighbor);
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_make_stores_corners);

	RUN_TEST(test_overlapping_boxes_intersect);
	RUN_TEST(test_box_intersects_itself);
	RUN_TEST(test_box_fully_inside_another_intersects);
	RUN_TEST(test_tiny_overlap_still_intersects);
	RUN_TEST(test_cross_shape_intersects);

	RUN_TEST(test_touching_on_x_face_does_not_intersect);
	RUN_TEST(test_touching_on_y_face_does_not_intersect);
	RUN_TEST(test_touching_on_z_face_does_not_intersect);
	RUN_TEST(test_touching_on_edge_does_not_intersect);
	RUN_TEST(test_touching_at_corner_does_not_intersect);

	RUN_TEST(test_separated_on_x_does_not_intersect);
	RUN_TEST(test_separated_on_y_does_not_intersect);
	RUN_TEST(test_separated_on_z_does_not_intersect);
	RUN_TEST(test_overlap_on_two_axes_is_not_enough);

	RUN_TEST(test_negative_boxes_overlap);
	RUN_TEST(test_negative_boxes_touching_do_not_intersect);
	RUN_TEST(test_negative_boxes_separated);
	RUN_TEST(test_box_spanning_zero_overlaps_negative_box);
	RUN_TEST(test_box_touching_origin_from_negative_side_does_not_intersect);

	RUN_TEST(test_offset_moves_both_corners);
	RUN_TEST(test_offset_negative);
	RUN_TEST(test_offset_by_zero_is_unchanged);
	RUN_TEST(test_offset_does_not_change_input);
	RUN_TEST(test_offset_into_neighbor_makes_it_intersect);

	RUN_TEST(test_expand_grows_both_sides);
	RUN_TEST(test_expand_each_axis_separately);
	RUN_TEST(test_expand_negative_shrinks);
	RUN_TEST(test_expand_box_with_negative_coordinates);
	RUN_TEST(test_expand_does_not_change_input);
	RUN_TEST(test_expand_makes_touching_neighbor_intersect);
	return UNITY_END();
}
