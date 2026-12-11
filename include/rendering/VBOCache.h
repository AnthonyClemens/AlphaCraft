#pragma once

#include <stdio.h>

void VBOCache_Init();
void VBOCache_Deinit();
void VBOCache_NextFrame();  // call once per frame, after C3D_FrameBegin

typedef struct {
	size_t size;
	void* memory;
} VBO_Block;

VBO_Block VBO_Alloc(size_t size);
void VBO_Free(VBO_Block block);