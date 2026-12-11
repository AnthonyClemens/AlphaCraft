#include <core/AABB.h>
#include <core/Vec3d.h>

AABB AABB_Make(double minX, double minY, double minZ, double maxX, double maxY, double maxZ) {
	(void)minX, (void)minY, (void)minZ, (void)maxX, (void)maxY, (void)maxZ;
	return (AABB){{minX, minY, minZ}, {maxX, maxY, maxZ}};
}

bool AABB_Intersects(AABB a, AABB b) {
	return a.min.x < b.max.x && a.max.x > b.min.x &&
	       a.min.y < b.max.y && a.max.y > b.min.y &&
	       a.min.z < b.max.z && a.max.z > b.min.z;
}

AABB AABB_Offset(AABB box, Vec3d by) {
	return (AABB){Vec3d_Add(box.min, by), Vec3d_Add(box.max, by)};
}

AABB AABB_Expand(AABB box, Vec3d amount) {
	return (AABB){Vec3d_Sub(box.min, amount), Vec3d_Add(box.max, amount)};
}
