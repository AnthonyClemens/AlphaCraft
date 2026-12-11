// Port of Modern Beta's Alpha 1.1.2_01 world generation.
// Copyright (c) 2021 B3spectacled, MIT License (see alpha/LICENSE-modern-beta).
#include "Alpha.h"

#include <math.h>
#include <string.h>

static void noiseInit(AlphaPortNoise* n, JRandom* r) {
	n->ox = jrandom_next_double(r) * 256.0;
	n->oy = jrandom_next_double(r) * 256.0;
	n->oz = jrandom_next_double(r) * 256.0;
	int perm[256];
	for (int i = 0; i < 256; i++) perm[i] = i;
	for (int i = 0; i < 256; i++) {
		int j = jrandom_next_int_bound(r, 256 - i) + i;
		int k = perm[i];
		perm[i] = perm[j];
		perm[j] = k;
		n->p[i] = n->p[i + 256] = (uint8_t)perm[i];
	}
}

void AlphaNoise_Init(AlphaPortNoise* n, int count, JRandom* r) {
	for (int i = 0; i < count; i++) noiseInit(&n[i], r);
}

// PerlinNoise.sampleXYZ (the vanilla y-flattening variant).
static double noiseSampleXYZ(const AlphaPortNoise* n, double x, double y, double z, double yScale, double yMax) {
	x += n->ox, y += n->oy, z += n->oz;
	int fx = mcFloor(x), fy = mcFloor(y), fz = mcFloor(z);
	x -= fx, y -= fy, z -= fz;

	double yOffset = 0.0;
	if (yScale != 0.0) {
		yOffset = (yMax >= 0.0 && yMax < y) ? yMax : y;
		yOffset = mcFloor(yOffset / yScale + 1.0000000116860974E-7) * yScale;
	}
	double oy = y - yOffset;

	const uint8_t* p = n->p;
	int X = fx & 255, Y = fy & 255, Z = fz & 255;
	int A = p[X] + Y, AA = p[A] + Z, AB = p[A + 1] + Z, B = p[X + 1] + Y, BA = p[B] + Z, BB = p[B + 1] + Z;
	double g0 = grad(p[AA], x, oy, z), g1 = grad(p[BA], x - 1, oy, z);
	double g2 = grad(p[AB], x, oy - 1, z), g3 = grad(p[BB], x - 1, oy - 1, z);
	double g4 = grad(p[AA + 1], x, oy, z - 1), g5 = grad(p[BA + 1], x - 1, oy, z - 1);
	double g6 = grad(p[AB + 1], x, oy - 1, z - 1), g7 = grad(p[BB + 1], x - 1, oy - 1, z - 1);
	double u = fade(x), v = fade(y), w = fade(z);
	return lerp(w, lerp(v, lerp(u, g0, g1), lerp(u, g2, g3)), lerp(v, lerp(u, g4, g5), lerp(u, g6, g7)));
}

// PerlinOctaveNoise.sample(x, y, z, scaleX, scaleY, scaleZ).
double AlphaNoise_Sample(const AlphaPortNoise* n, int count, double x, double y, double z, double sx, double sy, double sz) {
	double total = 0.0, f = 1.0;
	for (int i = 0; i < count; i++) {
		total += noiseSampleXYZ(&n[i], x * sx * f, y * sy * f, z * sz * f, sy * f, y * sy * f) / f;
		f /= 2.0;
	}
	return total;
}

// PerlinNoise.sampleAlpha, accumulating into arr (lerps cached across y, as in the original).
static void noiseSampleAlpha(const AlphaPortNoise* n, double* arr, double x, double y, double z, int sizeX, int sizeY, int sizeZ,
			     double scaleX, double scaleY, double scaleZ, double frequency) {
	const uint8_t* p = n->p;
	int ndx = 0, flagY = -1;
	double amp = 1.0 / frequency;
	double l0 = 0, l1 = 0, l2 = 0, l3 = 0;
	for (int sX = 0; sX < sizeX; sX++)
		for (int sZ = 0; sZ < sizeZ; sZ++)
			for (int sY = 0; sY < sizeY; sY++) {
				double cx = (x + sX) * scaleX + n->ox, cy = (y + sY) * scaleY + n->oy, cz = (z + sZ) * scaleZ + n->oz;
				int fx = mcFloor(cx), fy = mcFloor(cy), fz = mcFloor(cz);
				int X = fx & 255, Y = fy & 255, Z = fz & 255;
				cx -= fx, cy -= fy, cz -= fz;
				double u = fade(cx), v = fade(cy), w = fade(cz);
				if (sY == 0 || Y != flagY) {
					flagY = Y;
					int A = p[X] + Y, AA = p[A] + Z, AB = p[A + 1] + Z, B = p[X + 1] + Y, BA = p[B] + Z, BB = p[B + 1] + Z;
					l0 = lerp(u, grad(p[AA], cx, cy, cz), grad(p[BA], cx - 1, cy, cz));
					l1 = lerp(u, grad(p[AB], cx, cy - 1, cz), grad(p[BB], cx - 1, cy - 1, cz));
					l2 = lerp(u, grad(p[AA + 1], cx, cy, cz - 1), grad(p[BA + 1], cx - 1, cy, cz - 1));
					l3 = lerp(u, grad(p[AB + 1], cx, cy - 1, cz - 1), grad(p[BB + 1], cx - 1, cy - 1, cz - 1));
				}
				arr[ndx++] += lerp(w, lerp(v, l0, l1), lerp(v, l2, l3)) * amp;
			}
}

void AlphaNoise_SampleArea(const AlphaPortNoise* n, int count, double* arr, double x, double y, double z, int sizeX, int sizeY,
			      int sizeZ, double sx, double sy, double sz) {
	memset(arr, 0, sizeof(double) * sizeX * sizeY * sizeZ);
	double f = 1.0;
	for (int i = 0; i < count; i++) {
		noiseSampleAlpha(&n[i], arr, x, y, z, sizeX, sizeY, sizeZ, sx * f, sy * f, sz * f, f);
		f /= 2.0;
	}
}
