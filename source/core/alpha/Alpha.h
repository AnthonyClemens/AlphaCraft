// Port of Modern Beta's Alpha 1.1.2_01 world generation.
// Copyright (c) 2021 B3spectacled, MIT License (see alpha/LICENSE-modern-beta).
#pragma once

#include <core/AlphaPort.h>
#include <core/jrandom.h>

#define SEA_LEVEL 64

static inline int mcFloor(double d) {
	int i = (int)d;
	return d < i ? i - 1 : i;
}

static inline double fade(double t) { return t * t * t * (t * (t * 6.0 - 15.0) + 10.0); }

static inline double lerp(double t, double a, double b) { return a + t * (b - a); }

static inline double grad(int hash, double x, double y, double z) {
	int h = hash & 15;
	double u = h < 8 ? x : y;
	double v = h < 4 ? y : (h == 12 || h == 14) ? x : z;
	return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

void AlphaNoise_Init(AlphaPortNoise* noise, int octaves, JRandom* random);
double AlphaNoise_Sample(const AlphaPortNoise* noise, int octaves, double x, double y, double z, double sx, double sy, double sz);
void AlphaNoise_SampleArea(const AlphaPortNoise* noise, int octaves, double* out, double x, double y, double z, int sizeX, int sizeY,
			   int sizeZ, double sx, double sy, double sz);

// The three steps, in order.
void AlphaShape_Fill(const AlphaPort* gen, int chunkX, int chunkZ, Block out[16][ALPHA_PORT_HEIGHT][16]);
void AlphaSurface_Paint(const AlphaPort* gen, int chunkX, int chunkZ, Block out[16][ALPHA_PORT_HEIGHT][16]);
void AlphaCaves_Carve(const AlphaPort* gen, int chunkX, int chunkZ, Block out[16][ALPHA_PORT_HEIGHT][16]);
