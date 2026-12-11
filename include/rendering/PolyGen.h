#pragma once

#include <world/WorkQueue.h>
#include <world/World.h>
#include <entity/Player.h>

#include <rendering/VertexFmt.h>

void PolyGen_Init(World* world_, Player* player_);
void PolyGen_Deinit();

void PolyGen_Harvest();
// Drops meshes built but not yet installed. Call when leaving a world, after the worker has finished.
void PolyGen_DiscardPending();
void PolyGen_GeneratePolygons(WorkQueue* queue, WorkerItem item, void* this);
