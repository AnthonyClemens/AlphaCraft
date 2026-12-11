#pragma once

#include <stdbool.h>

#include <core/Physics.h>

#include <world/World.h>

#include <gui/Inventory.h>
#include <inventory/ItemStack.h>


#include <misc/Raycast.h>
#include <misc/VecMath.h>

#define PLAYER_EYEHEIGHT (1.65f)
#define PLAYER_HALFEYEDIFF (0.07f)

#define PLAYER_PLACE_REPLACE_TIMEOUT (0.2f)

typedef struct {
	float3 position;
	float3 prevPosition;  // last tick, for render interpolation
	float stepDistance;  // walked since the last footstep
	float partialTick;
	float pitch, yaw;
	float fovAdd, crouchAdd;
	float walkDist, prevWalkDist;    // ground distance walked, drives the view bob phase
	float bobAmount, prevBobAmount;  // 0 standing or in the air, 1 walking
	float swingTime;                 // seconds into the arm swing, -1 when not swinging
	bool swingQueued;
	bool grounded, jumped, sprinting, flying, crouching;
	World* world;

	float3 view;

	float3 velocity;
	float3 moveInput;

	float breakPlaceTimeout;

	ItemStack inventory[50];  // 10 x 5 fits the bottom screen

	int quickSelectBarSlots;
	int quickSelectBarSlot;
	ItemStack quickSelectBar[INVENTORY_QUICKSELECT_MAXSLOTS];  // TODO: do something when the window size changes

	Raycast_Result viewRayCast;
	bool blockInSeight, blockInActionRange;
} Player;

void Player_Init(Player* player, World* world);

void Player_Tick(Player* player);
void Player_FrameUpdate(Player* player, float dt);
// Call after ticking.
void Player_Update(Player* player);

float3 Player_RenderPosition(const Player* player);

// View-space camera offset for this frame: side is to the right, up is negative while dipping.
void Player_ViewBob(const Player* player, float* side, float* up);
// 0..1 through the current arm swing, or -1 when not swinging.
float Player_SwingProgress(const Player* player);
void Player_Swing(Player* player);

void Player_PlaceBlock(Player* player);
void Player_BreakBlock(Player* player);

void Player_Jump(Player* player, float3 accl);

void Player_Teleport(Player* player, float x, float y, float z);