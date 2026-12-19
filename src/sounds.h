// The sample library: fixed flash slots, flashed apart from the firmware. The
// layout is set in CMakeLists.txt, which also writes the slot images.
#pragma once
#include <stdint.h>
#include "pico/stdlib.h"

enum class SampleKind { LOOP, STINGER };

// What a filled slot starts with; the QOA file follows. Every sample has the output
// rate, SAMPLE_RATE_HZ: CMake checks it.
struct SlotHeader {
    uint32_t magic;
    uint32_t size; // bytes of the QOA file
    float preemphasis; // coefficient the file was encoded with, 0 is none
    float match_db; // gain in dB, at most 0, that levels it with the other channels
    char name[SLOT_NAME_BYTES]; // the label on the screen, zero terminated

    const uint8_t* data() const { return (const uint8_t*)(this + 1); }
};
static_assert(sizeof(SlotHeader) == SLOT_HEADER_BYTES, "CMakeLists.txt writes another header");

inline constexpr uint32_t slot_count(SampleKind kind) {
    return kind == SampleKind::LOOP ? LOOP_SLOTS : STINGER_SLOTS;
}

// The header of a slot, or null when the slot is empty.
inline const SlotHeader* sample_slot(
    SampleKind kind,
    uint32_t slot
) {
    if (slot >= slot_count(kind)) return nullptr;
    uint32_t offset = kind == SampleKind::LOOP
        ? LOOP_OFFSET + slot * LOOP_SLOT_BYTES
        : STINGER_OFFSET + slot * STINGER_SLOT_BYTES;
    const SlotHeader* header = (const SlotHeader*)(XIP_BASE + offset);
    return header->magic == SLOT_MAGIC ? header : nullptr;
}
