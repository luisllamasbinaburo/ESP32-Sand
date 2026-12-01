// Minimal Arduino API so the sketch can be compiled and run on a PC.
// Time is simulated: millis() only advances with delay() / SimAdvance(),
// and random() uses a fixed seed, so every run gives the same images.
#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif

extern unsigned long g_simMillis;

inline unsigned long millis() { return g_simMillis; }
inline void SimAdvance(unsigned long ms) { g_simMillis += ms; }
inline void delay(unsigned long ms) { SimAdvance(ms); }

// Own generator (not rand()) so the output is the same with every compiler
inline uint32_t& SimRandomState() { static uint32_t state = 12345; return state; }
inline void randomSeed(unsigned long seed) { SimRandomState() = seed ? (uint32_t)seed : 1; }
inline long random(long howbig)
{
	uint32_t& x = SimRandomState();
	x ^= x << 13; x ^= x >> 17; x ^= x << 5;   // xorshift32
	return howbig <= 0 ? 0 : (long)(x % (uint32_t)howbig);
}
inline long random(long howsmall, long howbig) { return howsmall >= howbig ? howsmall : howsmall + random(howbig - howsmall); }
