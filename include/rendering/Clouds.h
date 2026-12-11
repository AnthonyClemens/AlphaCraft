#pragma once

#include <citro3d.h>

#include <misc/VecMath.h>

void Clouds_Init();
void Clouds_Deinit();

#define CLOUD_HEIGHT 108.f
// Clouds get their own projection so they reach past the 128-block world far plane.
#define CLOUD_NEAR 0.5f
#define CLOUD_FAR 400.f

void Clouds_Render(int projUniform, C3D_Mtx* projectionview, float3 viewPos, double timeTicks);