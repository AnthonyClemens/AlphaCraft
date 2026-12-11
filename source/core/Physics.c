#include <core/Physics.h>

#include <core/AABB.h>
#include <math.h>

static const double Gravity = 10.0 * 2.0;
static const double MaxFallVelocity = -50.0;
static const double GroundFriction = 0.95;
static const double StopVelocity = 0.1;
static const double AirJumpedFactor = 0.2, AirFactor = 0.6, FlyFactor = 2.0, CrouchFactor = 0.5;

typedef enum { Step_X, Step_Y, Step_Z } StepAxis;

static double* axisOf(Vec3d* v, StepAxis axis) { return axis == Step_X ? &v->x : axis == Step_Y ? &v->y : &v->z; }

static AABB boxAt(const EntityBody* body, Vec3d feet) {
	double half = body->width / 2;
	return AABB_Make(feet.x - half, feet.y, feet.z - half, feet.x + half, feet.y + body->height, feet.z + half);
}

// Blocks you walk through. Thin blocks (snow layer, ladders, doors) are still full cubes for now.
static bool blocksMovement(Block block) {
	if (Block_IsLiquid(block)) return false;
	switch (block) {
		case Block_Air:
		case Block_Sapling:
		case Block_Dandelion:
		case Block_Rose:
		case Block_BrownMushroom:
		case Block_RedMushroom:
		case Block_Torch:
		case Block_Fire:
		case Block_RedstoneWire:
		case Block_Wheat:
		case Block_SignPost:
		case Block_WallSign:
		case Block_Rail:
		case Block_Lever:
		case Block_StonePressurePlate:
		case Block_WoodPressurePlate:
		case Block_RedstoneTorchOff:
		case Block_RedstoneTorch:
		case Block_StoneButton:
		case Block_SugarCane: return false;
		default: return true;
	}
}

static bool isSolid(BlockAccess world, int x, int y, int z) { return blocksMovement(BlockAccess_Get(world, x, y, z)); }

static bool collides(const EntityBody* body, BlockAccess world, Vec3d feet) {
	AABB box = boxAt(body, feet);
	for (int x = (int)floor(box.min.x); x <= (int)floor(box.max.x); x++)
		for (int y = (int)floor(box.min.y); y <= (int)floor(box.max.y); y++)
			for (int z = (int)floor(box.min.z); z <= (int)floor(box.max.z); z++) {
				if (!isSolid(world, x, y, z)) continue;
				if (AABB_Intersects(box, AABB_Make(x, y, z, x + 1, y + 1, z + 1))) return true;
			}
	return false;
}

static double speedFactorFor(const EntityBody* body) {
	if (!body->grounded && !body->flying) return body->jumped ? AirJumpedFactor : AirFactor;
	if (body->flying) return FlyFactor;
	if (body->crouching) return CrouchFactor;
	return 1.0;
}

static void applyFriction(EntityBody* body) {
	body->velocity.x *= GroundFriction;
	body->velocity.z *= GroundFriction;
	if (fabs(body->velocity.x) < StopVelocity) body->velocity.x = 0.0;
	if (fabs(body->velocity.z) < StopVelocity) body->velocity.z = 0.0;
}

void Physics_Jump(EntityBody* body, Vec3d push) {
	if (!body->grounded || body->flying) return;
	body->velocity = (Vec3d){push.x, body->jumpVelocity, push.z};
	body->jumped = true;
	body->crouching = false;
}

// Not in Alpha for the player, but on 3DS it's a comfort setting. Mobs always do it.
// Jumps when the block in front at foot level is solid and the whole body fits on top of it.
static void tryAutoJump(EntityBody* body, BlockAccess world, Vec3d before, Vec3d attempted, Vec3d input) {
	double dx = attempted.x - before.x, dz = attempted.z - before.z;
	double length = sqrt(dx * dx + dz * dz);
	if (length == 0.0) return;

	int x = (int)floor(body->position.x + dx / length);
	int z = (int)floor(body->position.z + dz / length);
	int feet = (int)floor(body->position.y);
	if (!isSolid(world, x, feet, z)) return;
	for (int y = feet + 1; y <= feet + (int)ceil(body->height); y++)
		if (isSolid(world, x, y, z)) return;

	Physics_Jump(body, input);
	applyFriction(body);
}

PhysicsResult Physics_Step(EntityBody* body, BlockAccess world, Vec3d input, double step) {
	PhysicsResult result = {0};
	Vec3d before = body->position;

	body->velocity.y -= Gravity * step;
	if (body->velocity.y < MaxFallVelocity) body->velocity.y = MaxFallVelocity;
	if (body->flying) body->velocity.y = 0.0;

	Vec3d wanted = Vec3d_Add(body->position, Vec3d_Add(Vec3d_Scale(body->velocity, step), Vec3d_Scale(input, step * speedFactorFor(body))));
	result.attempted = wanted;

	Vec3d moved = body->position;
	bool wasGrounded = body->grounded;
	body->grounded = false;

	static const StepAxis order[3] = {Step_X, Step_Z, Step_Y};
	for (int j = 0; j < 3; j++) {
		StepAxis axis = order[j];
		Vec3d tryPos = moved;
		*axisOf(&tryPos, axis) = *axisOf(&wanted, axis);

		if (!collides(body, world, tryPos)) {
			moved = tryPos;
		} else if (axis == Step_Y) {
			// Craftus clears x/z velocity on y collisions too.
			if (body->velocity.y < 0.0 || input.y < 0.0) body->grounded = true;
			body->jumped = false;
			body->velocity = (Vec3d){0, 0, 0};
		} else {
			result.hitWall = true;
			*axisOf(&body->velocity, axis) = 0.0;
		}
	}

	if (body->grounded && body->flying) body->flying = false;

	// Crouch edge-stop. Craftus quirk: only when moving on both x and z.
	Vec3d diff = Vec3d_Sub(moved, body->position);
	if (body->crouching && !body->grounded && wasGrounded && moved.y < body->position.y && diff.x != 0.0 && diff.z != 0.0) {
		moved = body->position;
		body->grounded = true;
		body->velocity.y = 0.0;
	}

	body->position = moved;
	applyFriction(body);

	if (result.hitWall && body->autoJump) tryAutoJump(body, world, before, wanted, input);

	return result;
}
