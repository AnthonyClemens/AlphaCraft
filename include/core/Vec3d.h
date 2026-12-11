#pragma once

#include <math.h>

typedef struct {
	double x;
	double y;
	double z;
} Vec3d;

static inline Vec3d Vec3d_Add(Vec3d a, Vec3d b) {
	return (Vec3d){a.x + b.x, a.y + b.y, a.z + b.z};
}

static inline Vec3d Vec3d_Sub(Vec3d a, Vec3d b) {
	return (Vec3d){a.x - b.x, a.y - b.y, a.z - b.z};
}

static inline Vec3d Vec3d_Scale(Vec3d v, double s) {
	return (Vec3d){v.x * s, v.y * s, v.z * s};
}

static inline double Vec3d_Dot(Vec3d a, Vec3d b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline double Vec3d_Length(Vec3d v) {
	return sqrt(Vec3d_Dot(v, v));
}