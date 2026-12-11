#pragma once

#include <stdbool.h>
#include <core/BlockAccess.h>
#include <core/Vec3d.h>

// No f suffix: 1.8f as a double is 1.7999999523.
#define PLAYER_HEIGHT 1.8
#define PLAYER_COLLISIONBOX_SIZE 0.65
#define PLAYER_JUMP_VELOCITY 6.7

// Anything that moves and collides with blocks: the player, and later mobs.
typedef struct {
	Vec3d position;  // feet, centered on x and z
	Vec3d velocity;
	double width, height;  // collision box, width on both x and z
	double jumpVelocity;
	bool grounded, jumped, flying, crouching;
	bool autoJump;  // jump when walking into a 1-block step
} EntityBody;

typedef struct {
	bool hitWall;
	Vec3d attempted;  // position before collision
} PhysicsResult;

PhysicsResult Physics_Step(EntityBody* body, BlockAccess world, Vec3d input, double step);

// Jumps if on the ground and not flying. push becomes the horizontal velocity.
void Physics_Jump(EntityBody* body, Vec3d push);
