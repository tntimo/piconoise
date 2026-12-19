// Everything to tune by ear, in one place. A volume level runs from 0 (silent) to
// VOLUME_MAX (gain 1, no change).
//
// Levels in dB, for VOLUME_MAX 64 and VOLUME_MIN_DB -18 (formula in gain.h):
//
//   level     0   1    8   16     24    32    40    48    56  64
//   dB   silent -18  -16 -13.7  -11.4  -9.1  -6.9  -4.6  -2.3   0
#pragma once
#include "channels.h"

// Number of volume levels above silent.
static constexpr int VOLUME_MAX = 64;

// Starting volume level of the whole mix. A saved volume replaces it at power-up,
// and so it does for every starting value below.
static constexpr int VOLUME_LEVEL = 50;

// Volume level 1, the quietest audible one, in dB, at most 0. Depends on the
// trimmer and speaker: see "Volume reference" in docs/hardware.md.
static constexpr float VOLUME_MIN_DB = -18.0f;

// The channels of the mix, one line each. The three lists together hold at most
// Screen::MAX_BARS - 1 channels. The generators are in channels.h. A loop or
// stinger channel plays a sample of its kind, chosen on the screen.
//
// level: starting volume level of the channel, a manual gain on top of its base
// gain (the measured match_db, see "Level matching" in docs/requirements.md).
// The top level plays the channel at its base gain.
static constexpr FunctionChannel FUNCTIONS[] = {
    // generator, level
    {BROWN_NOISE, 40},
};

// Loops play all the time.
static constexpr LoopChannel LOOPS[] = {
    // name, level
    {"RAIN", 60},
};

// A stinger plays once, at a random time between its min and max gap after the
// previous play ended (or after power-up). The gaps are in seconds, min at most
// max, both within the 16-bit range of gap_frames() in mixer.h.
static constexpr StingerChannel STINGERS[] = {
    // name, level, min gap, max gap
    {"THUNDER", 56, 30, 90},
};

// Animation: starting values of its four bars. The wobble and the fade work on
// the set levels, which stay as set.
//
// WOBBLE: how many volume levels each channel swings above and below its set
// level.
static constexpr int WOBBLE_LEVEL = 5;
// WOBBLE_SPEED: seconds of one wobble cycle (one swell and one sink). The bar runs
// from one step to the maximum, one step per press.
static constexpr int WOBBLE_SPEED_STEP_S = 5;
static constexpr int WOBBLE_SPEED_MAX_S = 300;
static constexpr int WOBBLE_SPEED_S = 90;
// FADE: how many volume levels the master drops by when FADE_MINUTES have passed.
// A drop above the set master volume ends silent before FADE_MINUTES, an equal
// drop at FADE_MINUTES.
static constexpr int FADE_LEVEL = 8;
// FADE_MINUTES: minutes from switch-on until the fade reaches its full drop. The
// bar runs from one step to the maximum, one step per press.
static constexpr int FADE_STEP_MINUTES = 10;
static constexpr int FADE_MAX_MINUTES = 600;
static constexpr int FADE_MINUTES = 180;

// Speed of each channel's wobble against the WOBBLE_SPEED_S cycle, in percent, in
// the order of the channels (generators, loops, stingers): positive is faster,
// negative slower. Different primes, so no two channels fall into step.
static constexpr int WOBBLE_FASTER_PERCENT[] = {11, -17, 13};

// Knee of the soft limiter on the mix (see soft_limit() in mixer.cpp), in sample
// units, at most INT16_MAX (full scale, no bend). The lower limit is checked there.
// Lower starts the bend earlier.
static constexpr int LIMITER_KNEE = 24576;

// A held up or down key repeats after the first delay, then at the repeat time.
// The delay is longer than a deliberate single press.
static constexpr int KEY_REPEAT_DELAY_MS = 400;
static constexpr int KEY_REPEAT_MS = 100;

// The display light goes off after this long without a press.
static constexpr int LIGHT_TIMEOUT_S = 60;

// Backlight brightness while on.
static constexpr int BACKLIGHT_PERCENT = 50;

// Quiet time after the last change before the settings are saved, so several
// steps write flash once.
static constexpr int SAVE_DELAY_S = 2;
