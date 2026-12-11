// Port of Modern Beta's Alpha 1.1.2_01 world generation.
// Copyright (c) 2021 B3spectacled, MIT License (see alpha/LICENSE-modern-beta).
#include "Alpha.h"

#include <math.h>
#include <string.h>

#define PI_F 3.141593f
#define LAVA_LEVEL 10
#define CAVE_FLOOR -0.7
#define CARVE_RANGE 8

// MathHelper.sin/cos use a 65536-entry table; plain sinf would change the caves.
static float sineTable[65536];
static int sineReady = 0;
static void initSine(void) {
	if (sineReady) return;
	for (int i = 0; i < 65536; i++) sineTable[i] = (float)sin(i * 3.141592653589793 * 2.0 / 65536.0);
	sineReady = 1;
}
static float mcSin(float f) { return sineTable[(int)(f * 10430.378f) & 65535]; }
static float mcCos(float f) { return sineTable[(int)(f * 10430.378f + 16384.0f) & 65535]; }

typedef struct {
	Block (*out)[ALPHA_PORT_HEIGHT][16];
	uint8_t mask[16][ALPHA_PORT_HEIGHT][16];
	int chunkX, chunkZ;
} Carve;

static int carvable(Block b) { return b == Block_Stone || b == Block_Cobblestone || b == Block_Dirt || b == Block_Grass; }

static int regionUncarvable(Carve* c, int minX, int maxX, int minY, int maxY, int minZ, int maxZ) {
	for (int x = minX; x < maxX; x++)
		for (int z = minZ; z < maxZ; z++)
			for (int y = maxY + 1; y >= minY - 1; y--) {
				if (y < 0 || y >= ALPHA_PORT_HEIGHT) continue;
				Block b = c->out[x][y][z];
				if (b == Block_Water || b == Block_FlowingWater) return 1;
				if ((b == Block_Lava || b == Block_FlowingLava) && y >= LAVA_LEVEL) return 1;
				int interior = x != minX && x != maxX - 1 && z != minZ && z != maxZ - 1;
				if (y != minY - 1 && interior) y = minY;
			}
	return 0;
}

static void carveRegion(Carve* c, double x, double y, double z, double hScale, double vScale) {
	double ctrX = c->chunkX * 16 + 8, ctrZ = c->chunkZ * 16 + 8;
	if (x < ctrX - 16.0 - hScale * 2.0 || z < ctrZ - 16.0 - hScale * 2.0 || x > ctrX + 16.0 + hScale * 2.0 ||
	    z > ctrZ + 16.0 + hScale * 2.0)
		return;
	int sx = c->chunkX * 16, sz = c->chunkZ * 16;
	int minX = mcFloor(x - hScale) - sx - 1, maxX = mcFloor(x + hScale) - sx + 1;
	int minY = mcFloor(y - vScale) - 1, maxY = mcFloor(y + vScale) + 1;
	int minZ = mcFloor(z - hScale) - sz - 1, maxZ = mcFloor(z + hScale) - sz + 1;
	if (minX < 0) minX = 0;
	if (maxX > 16) maxX = 16;
	if (minY < 1) minY = 1;
	if (maxY > ALPHA_PORT_HEIGHT - 8) maxY = ALPHA_PORT_HEIGHT - 8;
	if (minZ < 0) minZ = 0;
	if (maxZ > 16) maxZ = 16;
	if (regionUncarvable(c, minX, maxX, minY, maxY, minZ, maxZ)) return;

	for (int lx = minX; lx < maxX; lx++) {
		double rx = ((double)(lx + sx) + 0.5 - x) / hScale;
		for (int lz = minZ; lz < maxZ; lz++) {
			double rz = ((double)(lz + sz) + 0.5 - z) / hScale;
			int grass = 0;
			for (int ly = maxY; ly > minY; ly--) {
				double ry = ((double)(ly - 1) + 0.5 - y) / vScale;
				int inside = ry > CAVE_FLOOR && rx * rx + ry * ry + rz * rz < 1.0;
				if (!inside || c->mask[lx][ly][lz]) continue;
				c->mask[lx][ly][lz] = 1;
				Block b = c->out[lx][ly][lz];
				if (b == Block_Grass) grass = 1;
				if (!carvable(b)) continue;
				c->out[lx][ly][lz] = ly < LAVA_LEVEL ? Block_Lava : Block_Air;
				if (grass && ly > 0 && c->out[lx][ly - 1][lz] == Block_Dirt) c->out[lx][ly - 1][lz] = Block_Grass;
			}
		}
	}
}

static int canCarveBranch(Carve* c, double x, double z, int branch, int branchCount, float width) {
	double dx = x - (c->chunkX * 16 + 8), dz = z - (c->chunkZ * 16 + 8);
	double left = branchCount - branch, reach = width + 2.0f + 16.0f;
	return (dx * dx + dz * dz) - left * left <= reach * reach;
}

static void carveTunnels(Carve* c, JRandom* initial, double x, double y, double z, float width, float yaw, float pitch, int branch,
			 int branchCount, double yawPitchRatio) {
	float f2 = 0.0f, f3 = 0.0f;
	JRandom random;
	jrandom_init(&random, jrandom_next_long(initial));

	if (branchCount <= 0) {
		int maxStarts = 8 * 16 - 16;
		branchCount = maxStarts - jrandom_next_int_bound(&random, maxStarts / 4);
	}
	int noStarts = 0;
	if (branch == -1) {
		branch = branchCount / 2;
		noStarts = 1;
	}
	int randBranch = jrandom_next_int_bound(&random, branchCount / 2) + branchCount / 4;
	int vary = jrandom_next_int_bound(&random, 6) == 0;

	for (; branch < branchCount; branch++) {
		double hScale = 1.5 + (double)(mcSin(((float)branch * PI_F) / (float)branchCount) * width * 1.0f);
		double vScale = hScale * yawPitchRatio;
		float f4 = mcCos(pitch), f5 = mcSin(pitch);
		x += mcCos(yaw) * f4;
		y += f5;
		z += mcSin(yaw) * f4;
		pitch *= vary ? 0.92f : 0.7f;
		pitch += f3 * 0.1f;
		yaw += f2 * 0.1f;
		f3 *= 0.9f;
		f2 *= 0.75f;
		float a = jrandom_next_float(&random), b = jrandom_next_float(&random), d = jrandom_next_float(&random);
		f3 += (a - b) * d * 2.0f;
		a = jrandom_next_float(&random), b = jrandom_next_float(&random), d = jrandom_next_float(&random);
		f2 += (a - b) * d * 4.0f;

		if (!noStarts && branch == randBranch && width > 1.0f) {
			float w1 = jrandom_next_float(&random) * 0.5f + 0.5f;
			carveTunnels(c, initial, x, y, z, w1, yaw - 1.570796f, pitch / 3.0f, branch, branchCount, 1.0);
			float w2 = jrandom_next_float(&random) * 0.5f + 0.5f;
			carveTunnels(c, initial, x, y, z, w2, yaw + 1.570796f, pitch / 3.0f, branch, branchCount, 1.0);
			return;
		}
		if (!noStarts && jrandom_next_int_bound(&random, 4) == 0) continue;
		if (!canCarveBranch(c, x, z, branch, branchCount, width)) return;
		carveRegion(c, x, y, z, hScale, vScale);
		if (noStarts) break;
	}
}

// Caves starting in chunk (startX, startZ), carved into c's chunk.
static void carveFrom(Carve* c, JRandom* random, int startX, int startZ) {
	int caveCount = jrandom_next_int_bound(random, jrandom_next_int_bound(random, jrandom_next_int_bound(random, 40) + 1) + 1);
	if (jrandom_next_int_bound(random, 15) != 0) caveCount = 0;

	for (int i = 0; i < caveCount; i++) {
		double x = startX * 16 + jrandom_next_int_bound(random, 16);
		double y = jrandom_next_int_bound(random, jrandom_next_int_bound(random, 120) + 8);
		double z = startZ * 16 + jrandom_next_int_bound(random, 16);
		int tunnelCount = 1;
		if (jrandom_next_int_bound(random, 4) == 0) {
			float width = 1.0f + jrandom_next_float(random) * 6.0f;
			carveTunnels(c, random, x, y, z, width, 0.0f, 0.0f, -1, -1, 0.5);
			tunnelCount += jrandom_next_int_bound(random, 4);
		}
		for (int j = 0; j < tunnelCount; j++) {
			float yaw = jrandom_next_float(random) * PI_F * 2.0f;
			float pitch = ((jrandom_next_float(random) - 0.5f) * 2.0f) / 8.0f;
			float width = jrandom_next_float(random) * 2.0f;
			width += jrandom_next_float(random);
			carveTunnels(c, random, x, y, z, width, yaw, pitch, 0, 0, 1.0);
		}
	}
}

void AlphaCaves_Carve(const AlphaPort* g, int chunkX, int chunkZ, Block out[16][ALPHA_PORT_HEIGHT][16]) {
	static Carve c;  // only the chunk worker thread calls this
	initSine();
	memset(c.mask, 0, sizeof(c.mask));
	c.out = out, c.chunkX = chunkX, c.chunkZ = chunkZ;

	// Vanilla carver seeding (setCarverSeed), carver index 0.
	for (int sx = chunkX - CARVE_RANGE; sx <= chunkX + CARVE_RANGE; sx++)
		for (int sz = chunkZ - CARVE_RANGE; sz <= chunkZ + CARVE_RANGE; sz++) {
			JRandom r;
			jrandom_init(&r, g->seed);
			int64_t a = jrandom_next_long(&r), b = jrandom_next_long(&r);
			jrandom_init(&r, (int64_t)(((uint64_t)(int64_t)sx * (uint64_t)a) ^ ((uint64_t)(int64_t)sz * (uint64_t)b)) ^ g->seed);
			carveFrom(&c, &r, sx, sz);
		}
}
