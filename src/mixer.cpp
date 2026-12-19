#include "mixer.h"
#include <math.h>
#include "tuning.h"

static constexpr float TWO_PI = 6.2831853f;
static constexpr uint32_t FRAMES_PER_MINUTE = 60 * SAMPLE_RATE_HZ;

void Mixer::animate(uint32_t n) {
    // While the master is off, the wobble and the fade stay at their start.
    if (!master_.on()) {
        on_frames_ = 0;
        wobble_s_ = 0.0f;
        return;
    }
    // Counts up to the longest fade.
    constexpr uint32_t LONGEST = MINUTES_RANGE.max * MINUTES_RANGE.unit * FRAMES_PER_MINUTE;
    if (on_frames_ < LONGEST) on_frames_ += n;
    wobble_s_ += (float)n / SAMPLE_RATE_HZ;
}

int Mixer::wobble_levels(uint32_t i) const {
    if (!animation_[WOBBLE].on()) return 0;
    int period = animation_[WOBBLE_SPEED].value();
    float hertz = (100 + WOBBLE_FASTER_PERCENT[i]) / 100.0f / period;
    return (int)roundf(animation_[WOBBLE].level() * sinf(TWO_PI * hertz * wobble_s_));
}

int Mixer::fade_levels() const {
    if (!animation_[FADE].on()) return 0;
    uint64_t length = (uint64_t)animation_[FADE_MIN].value() * FRAMES_PER_MINUTE;
    if (on_frames_ >= length) return animation_[FADE].level();
    return animation_[FADE].level() * on_frames_ / length;
}

int Mixer::playing_level(uint32_t i) const {
    const Fader& f = i == 0 ? master_ : i < volume_count() ? *sources_[i - 1] : animation_[i - volume_count()];
    if (!f.on()) return 0;
    int level = f.level();
    if (i == 0) level -= fade_levels();
    else if (i < volume_count()) level += wobble_levels(i - 1);
    return std::clamp(level, f.range().min, f.range().max);
}

// Soft limiter for the mix. Below the knee the signal passes unchanged. Above
// it the signal bends toward full scale and never reaches it, so peaks that add
// up are rounded instead of clipped. The curve is
// knee + room * t / (room + t), t being the excess over the knee; its slope is
// 1 at the knee, so there is no kink.
static int16_t soft_limit(int32_t x) {
    constexpr int32_t KNEE = LIMITER_KNEE;
    constexpr int32_t ROOM = INT16_MAX - KNEE;
    // Larger inputs saturate anyway, and the clamp keeps ROOM * t in 32 bits.
    constexpr int32_t MAX_IN = 200000;
    static_assert((int64_t)ROOM * (MAX_IN - KNEE) <= INT32_MAX, "LIMITER_KNEE is too low");
    int32_t a = x < 0 ? -x : x;
    if (a > MAX_IN) a = MAX_IN;
    if (a > KNEE) {
        int32_t t = a - KNEE;
        a = KNEE + ROOM * t / (ROOM + t);
    }
    return (int16_t)(x < 0 ? -a : a);
}

void Mixer::mix(uint32_t* out, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) sum_[i] = 0;
    animate(n);
    for (uint32_t i = 0; i < source_count_; ++i) {
        Source& s = *sources_[i];
        int32_t gain = !previewed_ ? s.gain_at(s.level() + wobble_levels(i))
            : &s == previewed_ ? s.level_gain(s.level()) : 0;
        if (gain != 0) s.add_to(sum_, n, gain);
    }
    int32_t master = previewed_ ? master_.gain() : master_.gain_at(master_.level() - fade_levels());
    for (uint32_t i = 0; i < n; ++i) {
        uint16_t s = (uint16_t)scale(soft_limit(sum_[i]), master);
        out[i] = ((uint32_t)s << 16) | s;
    }
}
