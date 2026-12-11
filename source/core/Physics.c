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

static AABB bodyBoxAt(Vec3d feet) {
	double half = PLAYER_COLLISIONBOX_SIZE / 2;
	return AABB_Make(feet.x - half, feet.y, feet.z - half, feet.x + half, feet.y + PLAYER_HEIGHT, feet.z + half);
}

static bool collides(BlockAccess world, Vec3d feet) {
	AABB box = bodyBoxAt(feet);
	int fx = (int)floor(feet.x), fy = (int)floor(feet.y), fz = (int)floor(feet.z);
	for (int x = -1; x < 2; x++)
		for (int y = 0; y < 3; y++)
			for (int z = -1; z < 2; z++) {
				int bx = fx + x, by = fy + y, bz = fz + z;
				if (BlockAccess_Get(world, bx, by, bz) == Block_Air) continue;
				if (AABB_Intersects(box, AABB_Make(bx, by, bz, bx + 1, by + 1, bz + 1))) return true;
			}
	return false;
}

static double speedFactorFor(const PlayerBody* body) {
	if (!body->grounded && !body->flying) return body->jumped ? AirJumpedFactor : AirFactor;
	if (body->flying) return FlyFactor;
	if (body->crouching) return CrouchFactor;
	return 1.0;
}

PhysicsResult Physics_Step(PlayerBody* body, BlockAccess world, Vec3d input, double step) {
	PhysicsResult result = {0};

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

		if (!collides(world, tryPos)) {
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

	body->velocity.x *= GroundFriction;
	body->velocity.z *= GroundFriction;
	if (fabs(body->velocity.x) < StopVelocity) body->velocity.x = 0.0;
	if (fabs(body->velocity.z) < StopVelocity) body->velocity.z = 0.0;

	return result;
}
