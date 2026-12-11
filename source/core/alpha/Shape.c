// Port of Modern Beta's Alpha 1.1.2_01 world generation.
// Copyright (c) 2021 B3spectacled, MIT License (see alpha/LICENSE-modern-beta).
#include "Alpha.h"

#define NOISE_SIZE_Y 16  // vertical cells of 8 blocks
#define CELL_XZ 4
#define CELL_Y 8

// Modern Beta's Alpha preset. Floats in the original settings, so widened from float.
static const double CoordinateScale = (double)684.412f;
static const double HeightScale = (double)684.412f;
static const double LimitScale = 512.0;
static const double DepthNoiseScale = 100.0;
static const double MainScaleXZ = 80.0, MainScaleY = 160.0;
static const double BaseSize = 8.5, StretchY = 12.0;

static double clampedLerp(double target, double value, double delta) {
	if (delta < 0) return target;
	if (delta > 1) return value;
	return lerp(delta, target, value);
}

static void sampleColumn(const AlphaPort* g, double out[NOISE_SIZE_Y + 1], int noiseX, int noiseZ) {
	double scale = AlphaNoise_Sample(g->scale, 10, noiseX, 0, noiseZ, 1.0, 0.0, 1.0);
	double depth = AlphaNoise_Sample(g->depth, 16, noiseX, 0, noiseZ, DepthNoiseScale, 0.0, DepthNoiseScale);

	scale = (scale + 256.0) / 512.0;
	if (scale > 1.0) scale = 1.0;
	depth /= 8000.0;
	if (depth < 0.0) depth = -depth;
	depth = depth * 3.0 - 3.0;
	if (depth < 0.0) {
		depth /= 2.0;
		if (depth < -1.0) depth = -1.0;
		depth /= 1.4;
		depth /= 2.0;
		scale = 0.0;
	} else {
		if (depth > 1.0) depth = 1.0;
		depth /= 6.0;
	}
	scale += 0.5;
	depth = depth * BaseSize / 8.0;
	depth = BaseSize + depth * 4.0;

	for (int y = 0; y <= NOISE_SIZE_Y; y++) {
		double offset = ((double)y - depth) * StretchY / scale;
		if (offset < 0.0) offset *= 4.0;

		double mainNoise = (AlphaNoise_Sample(g->main, 8, noiseX, y, noiseZ, CoordinateScale / MainScaleXZ, HeightScale / MainScaleY,
						 CoordinateScale / MainScaleXZ) / 10.0 + 1.0) / 2.0;
		double density;
		if (mainNoise < 0.0)
			density = AlphaNoise_Sample(g->minLimit, 16, noiseX, y, noiseZ, CoordinateScale, HeightScale, CoordinateScale) / LimitScale;
		else if (mainNoise > 1.0)
			density = AlphaNoise_Sample(g->maxLimit, 16, noiseX, y, noiseZ, CoordinateScale, HeightScale, CoordinateScale) / LimitScale;
		else {
			double lo = AlphaNoise_Sample(g->minLimit, 16, noiseX, y, noiseZ, CoordinateScale, HeightScale, CoordinateScale) / LimitScale;
			double hi = AlphaNoise_Sample(g->maxLimit, 16, noiseX, y, noiseZ, CoordinateScale, HeightScale, CoordinateScale) / LimitScale;
			density = lo + (hi - lo) * mainNoise;
		}
		density -= offset;

		density = clampedLerp(-10.0, density, ((double)(NOISE_SIZE_Y - y) - 0.0) / 3.0);  // top slide
		density = clampedLerp(15.0, density, ((double)y - 0.0) / 3.0);                     // bottom slide
		out[y] = density;
	}
}

void AlphaShape_Fill(const AlphaPort* g, int chunkX, int chunkZ, Block out[16][ALPHA_PORT_HEIGHT][16]) {
	// The chunk worker has a 16 KiB stack; this scratch grid is 27 KiB.
	// Generation runs on that single worker thread, so keep it in static storage.
	static double noise[5][5][NOISE_SIZE_Y + 1];
	for (int x = 0; x < 5; x++)
		for (int z = 0; z < 5; z++) sampleColumn(g, noise[x][z], chunkX * 4 + x, chunkZ * 4 + z);

	for (int cx = 0; cx < 4; cx++)
		for (int cz = 0; cz < 4; cz++)
			for (int cy = 0; cy < NOISE_SIZE_Y; cy++) {
				double lNW = noise[cx][cz][cy], lSW = noise[cx][cz + 1][cy], lNE = noise[cx + 1][cz][cy], lSE = noise[cx + 1][cz + 1][cy];
				double uNW = noise[cx][cz][cy + 1], uSW = noise[cx][cz + 1][cy + 1], uNE = noise[cx + 1][cz][cy + 1],
				       uSE = noise[cx + 1][cz + 1][cy + 1];
				for (int sy = 0; sy < CELL_Y; sy++) {
					double dy = sy / (double)CELL_Y;
					double NW = lerp(dy, lNW, uNW), SW = lerp(dy, lSW, uSW), NE = lerp(dy, lNE, uNE), SE = lerp(dy, lSE, uSE);
					int y = cy * CELL_Y + sy;
					for (int sx = 0; sx < CELL_XZ; sx++) {
						double dx = sx / (double)CELL_XZ;
						double N = lerp(dx, NW, NE), S = lerp(dx, SW, SE);
						for (int sz = 0; sz < CELL_XZ; sz++) {
							double d = lerp(sz / (double)CELL_XZ, N, S);
							Block b = d > 0.0 ? Block_Stone : y < SEA_LEVEL ? Block_Water : Block_Air;
							out[cx * CELL_XZ + sx][y][cz * CELL_XZ + sz] = b;
						}
					}
				}
			}
}
