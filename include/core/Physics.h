#pragma once

#include <stdbool.h>
#include <core/BlockAccess.h>
#include <core/Vec3d.h>

// No f suffix: 1.8f as a double is 1.7999999523.
#define PLAYER_HEIGHT 1.8
#define PLAYER_COLLISIONBOX_SIZE 0.65

typedef struct {
	Vec3d position;
	Vec3d velocity;
	bool grounded, jumped, flying, crouching;
} PlayerBody;

typedef struct {
	bool hitWall;
	Vec3d attempted;  // position before collision, for auto-jump
} PhysicsResult;

PhysicsResult Physics_Step(PlayerBody* body, BlockAccess world, Vec3d input, double step);
