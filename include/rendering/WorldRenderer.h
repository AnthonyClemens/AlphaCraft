#pragma once

#include <stdbool.h>

#include <world/World.h>
#include <entity/Player.h>
#include <world/WorkQueue.h>

#include <rendering/Camera.h>

void WorldRenderer_Init(Player* player_, World* world_, WorkQueue* workqueue_, int projectionUniform_);
void WorldRenderer_Deinit();

void WorldRenderer_Render(float iod);

// Whether the camera is inside water, for the underwater fog and background.
bool WorldRenderer_HeadInWater();

// Queues mesh builds for chunks that changed. True once every loaded chunk's mesh is current.
bool WorldRenderer_UpdateMeshes();