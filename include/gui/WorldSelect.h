#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <world/World.h>

typedef struct {
    char worldName[WORLD_NAME_SIZE];
    GeneratorSettings settings;    
} WorldSelect_Result;

void WorldSelect_Init();
void WorldSelect_Deinit();

void WorldSelect_Render();
// out_seed is only set for new worlds.
bool WorldSelect_Update(char* out_worldpath, char* out_name, WorldGenType* worldType, int64_t* out_seed, bool* newWorld);

void WorldSelect_ScanWorlds();