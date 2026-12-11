#include <entity/Player.h>
#include <audio/Sound.h>
#include <stdlib.h>
#include <math.h>

#define PHYSICS_STEPS_PER_TICK 3
static const double PhysicsStep = 1.0 / 60.0;
#define STEP_LENGTH 2.0f  // blocks walked between footsteps

void Player_Init(Player* player, World* world) {
	player->position = f3_new(0.f, 0.f, 0.f);

	player->bobbing = 0.f;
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

	player->autoJumpEnabled = true;
}

void Player_Update(Player* player) {
	player->view = f3_new(-sinf(player->yaw) * cosf(player->pitch), sinf(player->pitch), -cosf(player->yaw) * cosf(player->pitch));

	player->blockInSeight =
	    Raycast_Cast(player->world, f3_new(player->position.x, player->position.y + PLAYER_EYEHEIGHT, player->position.z), player->view,
			 &player->viewRayCast);
	player->blockInActionRange = player->blockInSeight && player->viewRayCast.distSqr < 5.f * 5.f * 5.f;
}

void Player_Jump(Player* player, float3 accl) {
	if (player->grounded && !player->flying) {
		player->velocity.x = accl.x;
		player->velocity.z = accl.z;
		player->velocity.y = 6.7f;
		player->jumped = true;
		player->crouching = false;
	}
}

static Block worldGetBlock(void* ctx, int x, int y, int z) { return World_GetBlock((World*)ctx, x, y, z); }

static PlayerBody bodyOf(const Player* player) {
	return (PlayerBody){
	    .position = {player->position.x, player->position.y, player->position.z},
	    .velocity = {player->velocity.x, player->velocity.y, player->velocity.z},
	    .grounded = player->grounded,
	    .jumped = player->jumped,
	    .flying = player->flying,
	    .crouching = player->crouching,
	};
}

static void applyBody(Player* player, const PlayerBody* body) {
	player->position = f3_new(body->position.x, body->position.y, body->position.z);
	player->velocity = f3_new(body->velocity.x, body->velocity.y, body->velocity.z);
	player->grounded = body->grounded;
	player->jumped = body->jumped;
	player->flying = body->flying;
	player->crouching = body->crouching;
}

// Not technically in Alpha, but good to keep on 3DS
static void autoJump(Player* player, float3 before, Vec3d attempted, float3 accl) {
	float3 dir = f3_nrm(f3_sub(f3_new(attempted.x, attempted.y, attempted.z), before));
	int x = FastFloor(player->position.x + dir.x);
	int y = FastFloor(player->position.y + dir.y);
	int z = FastFloor(player->position.z + dir.z);
	Block head = World_GetBlock(player->world, x, y + 2, z);
	Block landing = World_GetBlock(player->world, x, y + 1, z);
	if (head != Block_Air || landing == Block_Air) return;

	Player_Jump(player, accl);
	player->velocity.x *= 0.95f;
	player->velocity.z *= 0.95f;
	if (ABS(player->velocity.x) < 0.1f) player->velocity.x = 0.f;
	if (ABS(player->velocity.z) < 0.1f) player->velocity.z = 0.f;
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

void Player_Tick(Player* player) {
	player->prevPosition = player->position;

	BlockAccess world = {worldGetBlock, player->world};
	float3 accl = player->moveInput;
	Vec3d input = {accl.x, accl.y, accl.z};

	for (int i = 0; i < PHYSICS_STEPS_PER_TICK; i++) {
		float3 before = player->position;
		PlayerBody body = bodyOf(player);
		PhysicsResult result = Physics_Step(&body, world, input, PhysicsStep);
		applyBody(player, &body);

		if (result.hitWall && player->autoJumpEnabled) autoJump(player, before, result.attempted, accl);
	}

	updateFootsteps(player);
}

void Player_FrameUpdate(Player* player, float dt) {
	player->breakPlaceTimeout -= dt;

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
	if (player->breakPlaceTimeout < 0.f) player->breakPlaceTimeout = PLAYER_PLACE_REPLACE_TIMEOUT;
}

void Player_BreakBlock(Player* player) {
	if (player->world && player->blockInActionRange && player->breakPlaceTimeout < 0.f) {
		Block block = World_GetBlock(player->world, player->viewRayCast.x, player->viewRayCast.y, player->viewRayCast.z);
		World_SetBlock(player->world, player->viewRayCast.x, player->viewRayCast.y, player->viewRayCast.z, Block_Air);
		Sound_PlayBlock("dig", block, 1.0f, 0.8f);
	}
	if (player->breakPlaceTimeout < 0.f) player->breakPlaceTimeout = PLAYER_PLACE_REPLACE_TIMEOUT;
}

void Player_Teleport(Player* player, float x, float y, float z) {
	player->position.x = x;
	player->position.y = y;
	player->position.z = z;
	player->prevPosition = player->position;

	player->velocity = f3_new(0, 0, 0);
	Player_Update(player);
}