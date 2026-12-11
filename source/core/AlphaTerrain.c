#include <core/AlphaTerrain.h>

#include <core/jmath.h>
#include <core/jrandom.h>

// Density is sampled on a coarse grid and trilinearly interpolated in between.
#define CELL_XZ 4
#define CELL_Y 8
#define GRID_XZ (16 / CELL_XZ + 1)
#define GRID_Y (ALPHA_WORLD_HEIGHT / CELL_Y + 1)

// Shape tuning. Not from Alpha; adjust by eye against public Alpha screenshots.
static const double LandLevel = 68.0;           // typical ground height
static const double BaseScale = 1.0 / 320.0;
static const double BaseRange = 18.0;           // lowlands/uplands, +/- around LandLevel
static const double RoughScale = 1.0 / 200.0;
static const double HillScale = 1.0 / 90.0;
static const double HillHeight = 50.0;          // extra height in rough areas
static const double DensityScaleXZ = 1.0 / 48.0;
static const double DensityScaleY = 1.0 / 22.0;
static const double CarveCalm = 5.0;            // 3D noise strength in calm areas
static const double CarveRough = 26.0;          // and in rough areas (cliffs, overhangs)

void AlphaTerrain_Init(AlphaTerrain* terrain, int64_t seed) {
	terrain->seed = seed;
	JRandom rng;
	jrandom_init(&rng, seed);
	for (int i = 0; i < ALPHA_DENSITY_OCTAVES; i++) PerlinNoise_Init(&terrain->density[i], jrandom_next_long(&rng));
	PerlinNoise_Init(&terrain->baseHeight, jrandom_next_long(&rng));
	PerlinNoise_Init(&terrain->roughness, jrandom_next_long(&rng));
}

static double fbm3(const AlphaTerrain* t, double x, double y, double z) {
	double sum = 0, weight = 0, amp = 1;
	for (int i = 0; i < ALPHA_DENSITY_OCTAVES; i++) {
		sum += PerlinNoise_Sample(&t->density[i], x, y, z) * amp;
		weight += amp;
		x *= 2, y *= 2, z *= 2;
		amp *= 0.5;
	}
	return sum / weight;
}

// Density at a grid corner, in world block coordinates. > 0 means solid.
static double cornerDensity(const AlphaTerrain* t, int x, int y, int z) {
	double r = PerlinNoise_Sample(&t->roughness, x * RoughScale, 0.5, z * RoughScale) * 1.5 + 0.5;
	if (r < 0) r = 0;
	if (r > 1) r = 1;

	double base = LandLevel + PerlinNoise_Sample(&t->baseHeight, x * BaseScale, 0.5, z * BaseScale) * 1.4 * BaseRange;
	double hills = PerlinNoise_Sample(&t->baseHeight, x * HillScale, 10.5, z * HillScale);
	if (hills < 0) hills *= 0.3;  // mostly bumps up, rarely dips
	base += hills * 1.4 * HillHeight * r;

	double carve = fbm3(t, x * DensityScaleXZ, y * DensityScaleY, z * DensityScaleXZ) * 1.4;
	return (base - y) + carve * (CarveCalm + (CarveRough - CarveCalm) * r);
}

static double lerp(double t, double a, double b) { return a + t * (b - a); }

static int floorDiv(int a, int b) { return jfloor((double)a / b); }

// Trilinear interpolation inside one grid cell; c[x][y][z] are the cell's 8 corners.
static double interpolate(const double c[2][2][2], double fx, double fy, double fz) {
	double x00 = lerp(fx, c[0][0][0], c[1][0][0]), x10 = lerp(fx, c[0][1][0], c[1][1][0]);
	double x01 = lerp(fx, c[0][0][1], c[1][0][1]), x11 = lerp(fx, c[0][1][1], c[1][1][1]);
	return lerp(fz, lerp(fy, x00, x10), lerp(fy, x01, x11));
}

static bool solidFromDensity(double d, int y) {
	if (y <= 0) return true;
	if (y >= ALPHA_WORLD_HEIGHT - 1) return false;
	return d > 0;
}

bool AlphaTerrain_IsSolid(const AlphaTerrain* t, int x, int y, int z) {
	if (y <= 0 || y >= ALPHA_WORLD_HEIGHT - 1) return solidFromDensity(0, y);
	int gx = floorDiv(x, CELL_XZ), gy = y / CELL_Y, gz = floorDiv(z, CELL_XZ);
	double c[2][2][2];
	for (int i = 0; i < 2; i++)
		for (int j = 0; j < 2; j++)
			for (int k = 0; k < 2; k++) c[i][j][k] = cornerDensity(t, (gx + i) * CELL_XZ, (gy + j) * CELL_Y, (gz + k) * CELL_XZ);
	return solidFromDensity(interpolate(c, (double)(x - gx * CELL_XZ) / CELL_XZ, (double)(y - gy * CELL_Y) / CELL_Y,
					    (double)(z - gz * CELL_XZ) / CELL_XZ),
				y);
}

static Block surfaceBlock(int y) { return y >= ALPHA_SEA_LEVEL - 2 && y <= ALPHA_SEA_LEVEL + 1 ? Block_Sand : Block_Grass; }
static Block fillerBlock(Block surface) { return surface == Block_Sand ? Block_Sand : Block_Dirt; }

void AlphaTerrain_FillChunk(const AlphaTerrain* t, int chunkX, int chunkZ, AlphaSetBlockFn set, void* ctx) {
	double grid[GRID_XZ][GRID_Y][GRID_XZ];
	int baseX = chunkX * 16, baseZ = chunkZ * 16;
	for (int i = 0; i < GRID_XZ; i++)
		for (int j = 0; j < GRID_Y; j++)
			for (int k = 0; k < GRID_XZ; k++) grid[i][j][k] = cornerDensity(t, baseX + i * CELL_XZ, j * CELL_Y, baseZ + k * CELL_XZ);

	for (int x = 0; x < 16; x++) {
		for (int z = 0; z < 16; z++) {
			int gx = x / CELL_XZ, gz = z / CELL_XZ;
			double fx = (double)(x % CELL_XZ) / CELL_XZ, fz = (double)(z % CELL_XZ) / CELL_XZ;

			// Top down, so each exposed top gets grass/sand and the few blocks under it dirt/sand.
			int depth = -1;
			Block filler = Block_Dirt;
			for (int y = ALPHA_WORLD_HEIGHT - 1; y >= 0; y--) {
				int gy = y / CELL_Y;
				if (gy >= GRID_Y - 1) gy = GRID_Y - 2;
				double c[2][2][2];
				for (int i = 0; i < 2; i++)
					for (int j = 0; j < 2; j++)
						for (int k = 0; k < 2; k++) c[i][j][k] = grid[gx + i][gy + j][gz + k];
				double d = interpolate(c, fx, (double)(y - gy * CELL_Y) / CELL_Y, fz);

				Block block = Block_Air;
				if (y == 0)
					block = Block_Bedrock;
				else if (solidFromDensity(d, y)) {
					if (depth < 0) {
						block = surfaceBlock(y);
						filler = fillerBlock(block);
						depth = 0;
					} else if (depth <= 3)
						block = filler;
					else
						block = Block_Stone;
					depth++;
				} else
					depth = -1;
				set(ctx, x, y, z, block);
			}
		}
	}
}
