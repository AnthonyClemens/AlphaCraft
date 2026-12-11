#pragma once

#include <core/BlockId.h>

void Sound_Init(void);
void Sound_Deinit(void);
void Sound_Update(void);  // once per frame: frees clips that haven't played in a while

// name as in romfs/sounds/index.txt, e.g. "dig/grass" or "random/pop". Picks a random variation.
// volume 1.0 = as recorded, pitch 1.0 = normal speed. Main thread only.
void Sound_Play(const char* name, float volume, float pitch);

// kind is "dig" or "step"; the block picks the material, e.g. ("step", Block_Grass) plays "step/grass".
void Sound_PlayBlock(const char* kind, Block block, float volume, float pitch);
