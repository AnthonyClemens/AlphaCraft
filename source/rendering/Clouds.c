#include <rendering/Clouds.h>

#include <rendering/VertexFmt.h>

#include <sino/sino.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <rendering/TextureMap.h>

#include <stdio.h>

#define TEXTURE_SIZE 128
#define CLOUD_CELL_BLOCKS 12.0
#define CLOUD_DRIFT_BLOCKS_PER_TICK 0.05
#define CLOUD_HALF_SIZE CLOUD_FAR
#define TEXTURE_WORLD_SIZE (TEXTURE_SIZE * CLOUD_CELL_BLOCKS)

static WorldVertex vertices[] = {{{-1, 0, -1}, {0, 0}, {255, 255, 255}, {0, 0, 0}},
				 {{1, 0, -1}, {0, 0}, {255, 255, 255}, {0, 0, 0}},
				 {{1, 0, 1}, {0, 0}, {255, 255, 255}, {0, 0, 0}},
				 {{1, 0, 1}, {0, 0}, {255, 255, 255}, {0, 0, 0}},
				 {{-1, 0, 1}, {0, 0}, {255, 255, 255}, {0, 0, 0}},
				 {{-1, 0, -1}, {0, 0}, {255, 255, 255}, {0, 0, 0}}};

static C3D_Tex texture;
static C3D_FogLut fogLut;
static WorldVertex* cloudVBO;

void Clouds_Init() {
	uint8_t* map = (uint8_t*)malloc(TEXTURE_SIZE * TEXTURE_SIZE);
	for (int i = 0; i < TEXTURE_SIZE; i++) {
		for (int j = 0; j < TEXTURE_SIZE; j++) {
			// Features a few cells wide, roughly a third of the sky covered.
			float noise = sino_2d(j * 0.22f, i * 0.22f) + 0.2f * sino_2d(j * 0.9f + 17.f, i * 0.9f + 31.f);
			map[j + i * TEXTURE_SIZE] = (noise / 1.2f > 0.2f) * 15 | (15 << 4);
		}
	}
	C3D_TexInit(&texture, TEXTURE_SIZE, TEXTURE_SIZE, GPU_LA4);
	C3D_TexSetWrap(&texture, GPU_REPEAT, GPU_REPEAT);
	C3D_TexSetFilter(&texture, GPU_NEAREST, GPU_NEAREST);
	Texture_TileImage8(map, texture.data, TEXTURE_SIZE);

	free(map);

	// Clear until ~200 blocks, gone by CLOUD_FAR, so the edge of the layer is never visible.
	FogLut_Exp(&fogLut, 1.f / 280.f, 4.f, CLOUD_NEAR, CLOUD_FAR);

	cloudVBO = linearAlloc(sizeof(vertices));
	memcpy(cloudVBO, vertices, sizeof(vertices));
}

void Clouds_Deinit() {
	C3D_TexDelete(&texture);
	linearFree(cloudVBO);
}

// Wrapped to [-0.5, 0.5) so the int16 UVs never overflow.
static double wrappedTexCoord(double worldPos) {
	double t = worldPos / TEXTURE_WORLD_SIZE;
	return t - floor(t + 0.5);
}

void Clouds_Render(int projUniform, C3D_Mtx* projectionview, float3 viewPos, double timeTicks) {
	C3D_Mtx model;
	Mtx_Identity(&model);
	Mtx_Translate(&model, viewPos.x, CLOUD_HEIGHT, viewPos.z, true);
	Mtx_Scale(&model, CLOUD_HALF_SIZE, 1.f, CLOUD_HALF_SIZE);

	// Drawn first as background: different depth range than the world, so no depth test or write.
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	C3D_FogLutBind(&fogLut);
	C3D_CullFace(GPU_CULL_NONE);

	C3D_AlphaTest(true, GPU_GREATER, 0);

	C3D_TexBind(0, &texture);

	// The quad follows the camera, but UVs come from world position so the clouds stay put and drift west.
	double drift = timeTicks * CLOUD_DRIFT_BLOCKS_PER_TICK;
	double centerU = wrappedTexCoord(viewPos.x + drift);
	double centerV = wrappedTexCoord(viewPos.z);
	double halfSpan = CLOUD_HALF_SIZE / TEXTURE_WORLD_SIZE;
	for (int i = 0; i < 6; i++) {
		cloudVBO[i].uv[0] = (int16_t)((centerU + cloudVBO[i].xyz[0] * halfSpan) * INT16_MAX);
		cloudVBO[i].uv[1] = (int16_t)((centerV + cloudVBO[i].xyz[2] * halfSpan) * INT16_MAX);
	}
	GSPGPU_FlushDataCache(cloudVBO, sizeof(vertices));

	C3D_Mtx mvp;
	Mtx_Multiply(&mvp, projectionview, &model);

	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, projUniform, &mvp);

	C3D_BufInfo* bufInfo = C3D_GetBufInfo();
	BufInfo_Init(bufInfo);
	BufInfo_Add(bufInfo, cloudVBO, sizeof(WorldVertex), 4, 0x3210);

	C3D_DrawArrays(GPU_TRIANGLES, 0, 6);

	C3D_CullFace(GPU_CULL_BACK_CCW);

	C3D_AlphaTest(false, GPU_GREATER, 0);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
}
