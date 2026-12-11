#pragma once

#include <stdbool.h>
#include <core/Vec3d.h>

typedef struct {
	Vec3d min;
	Vec3d max;
} AABB;

AABB AABB_Make(double minX, double minY, double minZ, double maxX, double maxY, double maxZ);

// Touching doesn't count as intersecting.
bool AABB_Intersects(AABB a, AABB b);

AABB AABB_Offset(AABB box, Vec3d delta);

// Grows both sides of each axis; negative shrinks.
AABB AABB_Expand(AABB box, Vec3d amount);
