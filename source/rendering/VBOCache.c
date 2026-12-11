#include <rendering/VBOCache.h>

#include <vec/vec.h>

#include <3ds.h>

#define VBOCACHE_SAFE_FRAMES 2  // the GPU may still read a block this many frames after it's freed
#define VBOCACHE_HOARD_LIMIT (1024 * 1024)
#define VBOCACHE_MAX_SLACK 2048

typedef struct {
	VBO_Block block;
	uint32_t freedAt;
} FreedBlock;

static vec_t(FreedBlock) freedBlocks;  // oldest first
static size_t hoardedBytes;
static uint32_t frame;

static LightLock lock;

void VBOCache_Init() {
	vec_init(&freedBlocks);
	hoardedBytes = 0;
	frame = 0;
	LightLock_Init(&lock);
}
void VBOCache_Deinit() {
	FreedBlock freed;
	int i;
	vec_foreach (&freedBlocks, freed, i) { linearFree(freed.block.memory); }
	vec_deinit(&freedBlocks);
	hoardedBytes = 0;
}

static bool isSafe(const FreedBlock* freed) { return frame - freed->freedAt >= VBOCACHE_SAFE_FRAMES; }

static void take(int i) {
	hoardedBytes -= freedBlocks.data[i].block.size;
	vec_splice(&freedBlocks, i, 1);
}

// Frees safe blocks, oldest first, until the hoard is at most `limit` bytes.
static void release(size_t limit) {
	while (hoardedBytes > limit && freedBlocks.length > 0 && isSafe(&freedBlocks.data[0])) {
		linearFree(freedBlocks.data[0].block.memory);
		take(0);
	}
}

void VBOCache_NextFrame() {
	LightLock_Lock(&lock);
	frame++;
	release(VBOCACHE_HOARD_LIMIT);
	LightLock_Unlock(&lock);
}

VBO_Block VBO_Alloc(size_t size) {
	LightLock_Lock(&lock);
	int best = -1;
	for (int i = 0; i < freedBlocks.length; i++) {
		VBO_Block candidate = freedBlocks.data[i].block;
		if (!isSafe(&freedBlocks.data[i]) || candidate.size < size || candidate.size - size > VBOCACHE_MAX_SLACK) continue;
		if (best < 0 || candidate.size < freedBlocks.data[best].block.size) best = i;
	}
	VBO_Block block;
	if (best >= 0) {
		block = freedBlocks.data[best].block;
		take(best);
	} else {
		block.memory = linearAlloc(size);
		if (!block.memory) {
			release(0);
			block.memory = linearAlloc(size);
		}
		block.size = block.memory ? size : 0;
	}
	LightLock_Unlock(&lock);
	return block;
}

void VBO_Free(VBO_Block block) {
	if (block.size > 0 && block.memory != NULL) {
		LightLock_Lock(&lock);
		vec_push(&freedBlocks, ((FreedBlock){block, frame}));
		hoardedBytes += block.size;
		LightLock_Unlock(&lock);
	}
}
