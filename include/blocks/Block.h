#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <world/Direction.h>

#include <core/BlockId.h>

void Block_Init();
void Block_Deinit();

void* Block_GetTextureMap();

void Block_GetTexture(Block block, Direction direction, uint8_t metadata, int16_t* out_uv);

void Block_GetColor(Block block, uint8_t metadata, Direction direction, uint8_t out_rgb[]);

bool Block_Opaque(Block block, uint8_t metadata);

// Folder name shared by sounds/dig and sounds/step: "grass", "stone", "wood"...
const char* Block_SoundMaterial(Block block);

extern const char* BlockNames[BLOCK_ID_LIMIT];  // NULL for unused IDs
