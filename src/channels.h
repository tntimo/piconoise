// What a channel of the mix is made of. The channels themselves are listed in
// tuning.h.
#pragma once
#include "noise.h"

// A generator: a function that returns one sample per output frame.
struct Generator {
    const char* name; // the label on the screen
    float match_db; // gain in dB, at most 0, that levels it with the other channels
    int16_t (*next)();
};

// NOISE_MATCH_DB comes from sounds/noise.info (CMake).
inline constexpr Generator BROWN_NOISE = {"BROWN NOISE", (float)NOISE_MATCH_DB, brown};

// level is the starting volume level of a channel (gain.h). The name of a sample
// channel is its label on the screen; its sample is chosen there.
struct FunctionChannel {
    const Generator& generator;
    int level;
};

struct LoopChannel {
    const char* name;
    int level;
};

// A stinger repeats after a random gap from gap_min_s to gap_max_s seconds.
struct StingerChannel {
    const char* name;
    int level;
    unsigned gap_min_s;
    unsigned gap_max_s;
};
