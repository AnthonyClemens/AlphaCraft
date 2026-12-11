// Port of Modern Beta's Alpha 1.1.2_01 world generation.
// Copyright (c) 2021 B3spectacled, MIT License (see alpha/LICENSE-modern-beta).
#include "alpha/Alpha.h"

void AlphaPort_Init(AlphaPort* g, int64_t seed) {
	g->seed = seed;
	JRandom r;
	jrandom_init(&r, seed);
	AlphaNoise_Init(g->minLimit, 16, &r);
	AlphaNoise_Init(g->maxLimit, 16, &r);
	AlphaNoise_Init(g->main, 8, &r);
	AlphaNoise_Init(g->beach, 4, &r);
	AlphaNoise_Init(g->surface, 4, &r);
	AlphaNoise_Init(g->scale, 10, &r);
	AlphaNoise_Init(g->depth, 16, &r);
	AlphaNoise_Init(g->forest, 8, &r);
}

void AlphaPort_Generate(const AlphaPort* g, int chunkX, int chunkZ, Block out[16][ALPHA_PORT_HEIGHT][16]) {
	AlphaShape_Fill(g, chunkX, chunkZ, out);
	AlphaSurface_Paint(g, chunkX, chunkZ, out);
	AlphaCaves_Carve(g, chunkX, chunkZ, out);
}
