#include <entity/Player.h>
#include <audio/Sound.h>
#include <stdlib.h>
#include <math.h>

#define PHYSICS_STEPS_PER_TICK 3
static const double PhysicsStep = 1.0 / 60.0;
#define STEP_LENGTH 2.0f  // blocks walked between footsteps

#define BOB_STRIDE 3.0f        // blocks walked per full sway cycle
#define BOB_SWAY 0.05f         // blocks
#define BOB_DIP 0.1f           // blocks
#define BOB_WALK_SPEED 0.215f  // blocks per tick that counts as full bob
#define BOB_EASE 0.4f          // per tick, how fast the bob fades in and out
#define SWING_SECONDS (4 / 20.f)  // 4 ticks, timed per frame since it's only visual

void Player_Init(Player* player, World* world) {
	player->position = f3_new(0.f, 0.f, 0.f);

	player->walkDist = player->prevWalkDist = 0.f;
	player->bobAmount = player->prevBobAmount = 0.f;
	player->swingTime = -1.f;
	player->swingQueued = false;
	player->pitch = 0.f;
	player->yaw = 0.f;

	player->grounded = false;
	player->sprinting = false;
	player->world = world;

	player->fovAdd = 0.f;
	player->crouchAdd = 0.f;

	player->view = f3_new(0, 0, -1);

	player->crouching = false;
	player->flying = false;

	player->blockInSeight = false;
	player->blockInActionRange = false;

	player->velocity = f3_new(0, 0, 0);
	player->moveInput = f3_new(0, 0, 0);
	player->prevPosition = player->position;
	player->partialTick = 0.f;
	player->stepDistance = 0.f;

	player->breakPlaceTimeout = 0.f;

	player->quickSelectBarSlots = INVENTORY_QUICKSELECT_MAXSLOTS;
	player->quickSelectBarSlot = 0;
	{
		int l = 0;
		const Block creative[] = {Block_Stone, Block_Grass, Block_Dirt, Block_Cobblestone, Block_Planks, Block_Sapling, Block_Bedrock, Block_Water, Block_Lava, Block_Sand, Block_Gravel, Block_GoldOre, Block_IronOre, Block_CoalOre, Block_DiamondOre, Block_RedstoneOre, Block_Log, Block_Leaves, Block_Glass, Block_Wool, Block_Dandelion, Block_Rose, Block_BrownMushroom, Block_RedMushroom, Block_GoldBlock, Block_IronBlock, Block_DiamondBlock, Block_Slab, Block_Brick, Block_TNT, Block_Bookshelf, Block_MossyCobblestone, Block_Obsidian, Block_Torch, Block_RedstoneTorch, Block_MobSpawner, Block_Chest, Block_CraftingTable, Block_Furnace, Block_Ladder, Block_Rail, Block_WoodStairs, Block_Fence, Block_Snow, Block_Ice, Block_Clay, Block_Cactus, Block_SugarCane, Block_Jukebox, Block_Sponge};
		for (size_t i = 0; i < sizeof(creative) / sizeof(creative[0]); i++) player->inventory[l++] = (ItemStack){creative[i], 0, 1};
		while (l < (int)(sizeof(player->inventory) / sizeof(player->inventory[0]))) player->inventory[l++] = (ItemStack){Block_Air, 0, 0};

		for (int i = 0; i < INVENTORY_QUICKSELECT_MAXSLOTS; i++) player->quickSelectBar[i] = (ItemStack){Block_Air, 0, 0};
	}

}

void Player_Update(Player* player) {
	player->view = f3_new(-sinf(player->yaw) * cosf(player->pitch), sinf(player->pitch), -cosf(player->yaw) * cosf(player->pitch));

	player->blockInSeight =
	    Raycast_Cast(player->world, f3_new(player->position.x, player->position.y + PLAYER_EYEHEIGHT, player->position.z), player->view,
			 &player->viewRayCast);
	player->blockInActionRange = player->blockInSeight && player->viewRayCast.distSqr < 5.f * 5.f * 5.f;
}

static Block worldGetBlock(void* ctx, int x, int y, int z) { return World_GetBlock((World*)ctx, x, y, z); }

static EntityBody bodyOf(const Player* player) {
	return (EntityBody){
	    .position = {player->position.x, player->position.y, player->position.z},
	    .velocity = {player->velocity.x, player->velocity.y, player->velocity.z},
	    .width = PLAYER_COLLISIONBOX_SIZE,
	    .height = PLAYER_HEIGHT,
	    .jumpVelocity = PLAYER_JUMP_VELOCITY,
	    .grounded = player->grounded,
	    .jumped = player->jumped,
	    .flying = player->flying,
	    .crouching = player->crouching,
	    .autoJump = true,
	};
}

static void applyBody(Player* player, const EntityBody* body) {
	player->position = f3_new(body->position.x, body->position.y, body->position.z);
	player->velocity = f3_new(body->velocity.x, body->velocity.y, body->velocity.z);
	player->grounded = body->grounded;
	player->jumped = body->jumped;
	player->flying = body->flying;
	player->crouching = body->crouching;
}

void Player_Jump(Player* player, float3 accl) {
	EntityBody body = bodyOf(player);
	Physics_Jump(&body, (Vec3d){accl.x, accl.y, accl.z});
	applyBody(player, &body);
}

static void updateFootsteps(Player* player) {
	if (!player->grounded || player->flying) return;

	float dx = player->position.x - player->prevPosition.x;
	float dz = player->position.z - player->prevPosition.z;
	player->stepDistance += sqrtf(dx * dx + dz * dz);
	if (player->stepDistance < STEP_LENGTH) return;
	player->stepDistance -= STEP_LENGTH;

	Block below = World_GetBlock(player->world, FastFloor(player->position.x), FastFloor(player->position.y) - 1,
				     FastFloor(player->position.z));
	if (below == Block_Air) return;
	Sound_PlayBlock("step", below, 0.2f, 0.9f + (rand() % 21) / 100.f);
}

static void updateBob(Player* player) {
	player->prevWalkDist = player->walkDist;
	player->prevBobAmount = player->bobAmount;

	float dx = player->position.x - player->prevPosition.x;
	float dz = player->position.z - player->prevPosition.z;
	float moved = sqrtf(dx * dx + dz * dz);
	bool walking = player->grounded && !player->flying;
	if (walking) player->walkDist += moved;

	float target = walking ? fminf(moved / BOB_WALK_SPEED, 1.f) : 0.f;
	player->bobAmount += (target - player->bobAmount) * BOB_EASE;
}

void Player_Tick(Player* player) {
	player->prevPosition = player->position;

	BlockAccess world = {worldGetBlock, player->world};
	Vec3d input = {player->moveInput.x, player->moveInput.y, player->moveInput.z};

	for (int i = 0; i < PHYSICS_STEPS_PER_TICK; i++) {
		EntityBody body = bodyOf(player);
		Physics_Step(&body, world, input, PhysicsStep);
		applyBody(player, &body);
	}

	updateFootsteps(player);
	updateBob(player);
}

static float lerpf(float a, float b, float t) { return a + (b - a) * t; }

void Player_ViewBob(const Player* player, float* side, float* up) {
	float dist = lerpf(player->prevWalkDist, player->walkDist, player->partialTick);
	float amount = lerpf(player->prevBobAmount, player->bobAmount, player->partialTick);
	float phase = dist / BOB_STRIDE * 2.f * M_PI;
	*side = sinf(phase) * BOB_SWAY * amount;
	*up = -fabsf(cosf(phase)) * BOB_DIP * amount;
}

float Player_SwingProgress(const Player* player) {
	if (player->swingTime < 0.f) return -1.f;
	return player->swingTime / SWING_SECONDS;
}

void Player_Swing(Player* player) {
	if (player->swingTime < 0.f)
		player->swingTime = 0.f;
	else
		player->swingQueued = true;
}

static void updateSwing(Player* player, float dt) {
	if (player->swingTime < 0.f) return;
	player->swingTime += dt;
	if (player->swingTime < SWING_SECONDS) return;
	if (player->swingQueued) {
		player->swingTime -= SWING_SECONDS;
		player->swingQueued = false;
	} else {
		player->swingTime = -1.f;
	}
}

void Player_FrameUpdate(Player* player, float dt) {
	player->breakPlaceTimeout -= dt;
	updateSwing(player, dt);

	if (player->crouching && player->crouchAdd > -0.3f) player->crouchAdd -= dt * 2.f;
	if (!player->crouching && player->crouchAdd < 0.0f) player->crouchAdd += dt * 2.f;
}

float3 Player_RenderPosition(const Player* player) {
	float3 moved = f3_sub(player->position, player->prevPosition);
	return f3_add(player->prevPosition, f3_scl(moved, player->partialTick));
}

void Player_PlaceBlock(Player* player) {
	if (player->world && player->blockInActionRange && player->breakPlaceTimeout < 0.f) {
		const int* offset = DirectionToOffset[player->viewRayCast.direction];
		if (AABB_Overlap(player->position.x - PLAYER_COLLISIONBOX_SIZE / 2.f, player->position.y,
				 player->position.z - PLAYER_COLLISIONBOX_SIZE / 2.f, PLAYER_COLLISIONBOX_SIZE, PLAYER_HEIGHT,
				 PLAYER_COLLISIONBOX_SIZE, player->viewRayCast.x + offset[0], player->viewRayCast.y + offset[1],
				 player->viewRayCast.z + offset[2], 1.f, 1.f, 1.f))
			return;
		World_SetBlockAndMeta(player->world, player->viewRayCast.x + offset[0], player->viewRayCast.y + offset[1],
				      player->viewRayCast.z + offset[2], player->quickSelectBar[player->quickSelectBarSlot].block,
				      player->quickSelectBar[player->quickSelectBarSlot].meta);
	}
	if (player->breakPlaceTimeout < 0.f) {
		player->breakPlaceTimeout = PLAYER_PLACE_REPLACE_TIMEOUT;
		Player_Swing(player);
	}
}

void Player_BreakBlock(Player* player) {
	if (player->world && player->blockInActionRange && player->breakPlaceTimeout < 0.f) {
		Block block = World_GetBlock(player->world, player->viewRayCast.x, player->viewRayCast.y, player->viewRayCast.z);
		World_SetBlock(player->world, player->viewRayCast.x, player->viewRayCast.y, player->viewRayCast.z, Block_Air);
		Sound_PlayBlock("dig", block, 1.0f, 0.8f);
	}
	if (player->breakPlaceTimeout < 0.f) {
		player->breakPlaceTimeout = PLAYER_PLACE_REPLACE_TIMEOUT;
		Player_Swing(player);
	}
}

void Player_Teleport(Player* player, float x, float y, float z) {
	player->position.x = x;
	player->position.y = y;
	player->position.z = z;
	player->prevPosition = player->position;

	player->velocity = f3_new(0, 0, 0);
	Player_Update(player);
}