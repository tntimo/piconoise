// Saves the fader values and switches and the chosen samples in flash (see "Volume persistence" in
// docs/requirements.md). Records fill two sectors in turn, so a valid one
// survives a power cut.
#pragma once
#include <stdint.h>
#include <string.h>
#include "hardware/flash.h"
#include "mixer.h"

class Settings {
public:
    // Records alternate between two sectors (advance() relies on two).
    static constexpr uint32_t SECTORS = 2;

    // Chosen so that a Record divides a flash page.
    static constexpr uint32_t MAX_FADERS = 24;
    static constexpr uint32_t MAX_CHOICES = 4;
    static_assert(MAX_FADERS <= 32, "State::off has one bit per fader");

    // Restores the saved settings. The mixer has at most MAX_FADERS faders and
    // MAX_CHOICES sample sources.
    Settings(
        Mixer& mixer,
        uint32_t rate
    );

    // Call after each mixed block, with its frame count. True when a save is due.
    bool update(uint32_t frames);

    // True when the next save erases a sector, a long stop of flash access.
    bool needs_erase() const { return needs_erase_; }

    void save();

private:
    // The settings of the faders. A bar is saved as its value, not its level, so a
    // changed range keeps the setting.
    struct State {
        uint16_t values[MAX_FADERS];
        uint8_t slots[MAX_CHOICES]; // the chosen slot of each sample source
        uint32_t off; // bit i set: fader i is off
        bool operator==(const State& o) const { return memcmp(this, &o, sizeof(State)) == 0; }
    };

    struct Record {
        uint32_t sequence; // the highest is the newest
        State state;
        uint32_t check; // hash of the rest and of the fader names
    };
    static_assert(FLASH_PAGE_SIZE % sizeof(Record) == 0, "a record must not cross a flash page");

    static constexpr uint32_t SECTOR_SLOTS = FLASH_SECTOR_SIZE / sizeof(Record);
    static constexpr uint32_t SLOTS = SECTORS * SECTOR_SLOTS;

    static const Record& stored(uint32_t slot);
    static bool blank(
        uint32_t slot,
        uint32_t count
    );
    uint32_t check(const Record& record) const;
    // Picks the slot for the save after the one in slot last.
    void advance(uint32_t last);
    State current() const;
    void restore(const State& state);
    // Erases and programs, with flash access stopped.
    static void write_flash(void* self);

    Mixer& mixer_;
    const uint32_t delay_frames_;
    uint32_t seed_; // hash of the fader names
    Record saved_ = {}; // what flash holds, or the defaults
    State seen_;    // the faders at the last update
    uint32_t quiet_frames_ = 0;
    uint32_t next_slot_ = 0;
    bool needs_erase_ = false;
};
