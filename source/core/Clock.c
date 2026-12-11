#include <core/Clock.h>

void Clock_Init(Clock* clock, double tick_ms, int max_ticks){
    clock->accum_ms = 0.0;
	clock->tick_ms = tick_ms;
	clock->max_ticks = max_ticks;
}

// Add elapsed real time and return how many ticks to run now (0..max_ticks).
int Clock_Advance(Clock* clock, double elapsed_ms){
    if (elapsed_ms < 0) return 0;
    clock->accum_ms += elapsed_ms;
    int ticks = 0;
    while (clock->accum_ms >= clock->tick_ms) {
        if(ticks == clock->max_ticks){
            clock->accum_ms = 0;
            break;
        }
        ticks++;
        clock->accum_ms -= clock->tick_ms;
    }
    return ticks;
}

// Drop any banked time. Call when a world loads or the game resumes.
void Clock_Reset(Clock* clock){
    clock->accum_ms = 0.0;
}

double Clock_Alpha(const Clock* clock) {
	double alpha = clock->accum_ms / clock->tick_ms;
	if (alpha < 0.0) return 0.0;
	if (alpha >= 1.0) return 0.0;
	return alpha;
}
