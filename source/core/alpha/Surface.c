// Port of Modern Beta's Alpha 1.1.2_01 world generation.
// Copyright (c) 2021 B3spectacled, MIT License (see alpha/LICENSE-modern-beta).
#include "Alpha.h"

#include <string.h>

void AlphaSurface_Paint(const AlphaPort* g, int chunkX, int chunkZ, Block out[16][ALPHA_PORT_HEIGHT][16]) {
	static double sand[256], gravel[256], surf[256];  // only the chunk worker thread calls this
	const double s = 0.03125;
	AlphaNoise_SampleArea(g->beach, 4, sand, chunkX * 16, chunkZ * 16, 0.0, 16, 16, 1, s, s, 1.0);
	AlphaNoise_SampleArea(g->beach, 4, gravel, chunkZ * 16, 109.0134, chunkX * 16, 16, 1, 16, s, 1.0, s);
	AlphaNoise_SampleArea(g->surface, 4, surf, chunkX * 16, chunkZ * 16, 0.0, 16, 16, 1, s * 2, s * 2, s * 2);

	JRandom rand;
	jrandom_init(&rand, (int64_t)((uint64_t)(int64_t)chunkX * 0x4f9939f508ULL + (uint64_t)(int64_t)chunkZ * 0x1ef1565bd5ULL));

	for (int x = 0; x < 16; x++)
		for (int z = 0; z < 16; z++) {
			int i = x + z * 16;
			int genSand = sand[i] + jrandom_next_double(&rand) * 0.2 > 0.0;
			int genGravel = gravel[i] + jrandom_next_double(&rand) * 0.2 > 3.0;
			int surfaceDepth = (int)(surf[i] / 3.0 + 3.0 + jrandom_next_double(&rand) * 0.25);
			int runDepth = -1;
			Block top = Block_Grass, filler = Block_Dirt;

			for (int y = ALPHA_PORT_HEIGHT - 1; y >= 0; y--) {
				if (y <= jrandom_next_int_bound(&rand, 6) - 1 || y <= 0) {
					out[x][y][z] = Block_Bedrock;
					continue;
				}
				Block b = out[x][y][z];
				if (b == Block_Air) {
					runDepth = -1;
					continue;
				}
				if (b != Block_Stone) continue;

				if (runDepth == -1) {
					if (surfaceDepth <= 0) {
						top = Block_Air;
						filler = Block_Stone;
					} else if (y >= SEA_LEVEL - 4 && y <= SEA_LEVEL + 1) {
						top = Block_Grass;
						filler = Block_Dirt;
						if (genGravel) top = Block_Air, filler = Block_Gravel;
						if (genSand) top = Block_Sand, filler = Block_Sand;
					}
					runDepth = surfaceDepth;
					if (y < SEA_LEVEL && top == Block_Air) top = Block_Water;
					int aboveAir = y + 1 < ALPHA_PORT_HEIGHT && out[x][y + 1][z] == Block_Air;
					out[x][y][z] = (y >= SEA_LEVEL - 1 || aboveAir) ? top : filler;
					continue;
				}
				if (runDepth > 0) {
					runDepth--;
					out[x][y][z] = filler;
				}
			}
		}
}
