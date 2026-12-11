#pragma once

typedef struct {
	double accum_ms;
	double tick_ms;
	int max_ticks;
} Clock;

// Set up a clock. Starts with nothing banked.
void Clock_Init(Clock* clock, double tick_ms, int max_ticks);

// Add elapsed real time and return how many ticks to run now (0..max_ticks).
int Clock_Advance(Clock* clock, double elapsed_ms);

// Drop any banked time. Call when a world loads or the game resumes.
void Clock_Reset(Clock* clock);

// 0..1 progress into the next tick, for render interpolation.
double Clock_Alpha(const Clock* clock);