#pragma once

#include <stdbool.h>

#include <core/AlphaTerrain.h>
#include <world/World.h>

typedef struct {
	World* world;
	AlphaTerrain terrain;
	bool seeded;
} AlphaGen;

void Alpha_Init(AlphaGen* gen, World* world);
void Alpha_Generate(WorkQueue* queue, WorkerItem item, void* this);
void Alpha_Decorate(WorkQueue* queue, WorkerItem item, void* this);
