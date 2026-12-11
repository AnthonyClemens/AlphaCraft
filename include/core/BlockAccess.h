#pragma once

#include <core/BlockId.h>

// Out of range or unloaded returns Block_Air, same as World_GetBlock.
typedef Block (*GetBlockFn)(void* ctx, int x, int y, int z);

typedef struct {
	GetBlockFn get;
	void* ctx;
} BlockAccess;

static inline Block BlockAccess_Get(BlockAccess access, int x, int y, int z) {
	return access.get(access.ctx, x, y, z);
}
