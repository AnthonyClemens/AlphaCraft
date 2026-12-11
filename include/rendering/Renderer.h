#pragma once

#include <entity/Player.h>
#include <world/WorkQueue.h>
#include <world/World.h>
#include <GameStates.h>

// The renderer is a singleton because the graphics API underneath it is one too
// 0xRRGGBB. Fog must match the sky or distant clouds and terrain stand out against it.
#define SKY_COLOR 0xC0D8FF
#define SKY_COLOR_RGBA ((SKY_COLOR << 8) | 0xFF)
#define SKY_COLOR_FOG (((SKY_COLOR & 0xFF) << 16) | (SKY_COLOR & 0xFF00) | ((SKY_COLOR >> 16) & 0xFF))  // C3D_FogColor is 0xBBGGRR

void Renderer_Init(World* world_, Player* player_, WorkQueue* queue, GameState* gamestate_);
void Renderer_Deinit();

void Renderer_Render();