#pragma once

#include <stdbool.h>
#include <stdint.h>

// Whole number -> used as-is; other text -> Java String.hashCode (as Minecraft does).
// Returns false for blank text, so the caller can pick a random seed.
bool Seed_FromText(const char* text, int64_t* out_seed);
