// I2S output: stereo frames go through a ring to the PIO by DMA, with no CPU
// help once started.
#pragma once
#include <stdint.h>
#include "pico/stdlib.h"

// Ring size, a power of two for the DMA wrap. 8192 frames (32 KB) is the DMA's
// largest, needed for ERASE_QUEUE_FRAMES (piconoise.cpp).
static constexpr uint32_t RING_FRAMES_LOG2 = 13;
static constexpr uint32_t RING_FRAMES = 1u << RING_FRAMES_LOG2;

class I2sOut {
public:
    // Sets up the PIO: data on din_pin, bit clock on bck_pin, word clock on
    // bck_pin + 1, at rate frames per second. The PCM5101A has no rate setting:
    // it measures LRCK and BCK, which the PIO clock divider produces (see
    // i2s.pio for the BCK limit). Silent until start().
    I2sOut(
        uint din_pin,
        uint bck_pin,
        uint32_t rate
    );

    // Frames in the ring that have not played yet.
    uint32_t queued_frames() const;

    // Queues n frames. Keep under RING_FRAMES queued: full looks like empty.
    void write(const uint32_t* frames, uint32_t n);

    // Starts playing the queued frames.
    void start();

private:
    alignas(RING_FRAMES * 4) uint32_t ring_[RING_FRAMES];
    uint32_t write_ = 0;
    uint dma_channel_;
};
