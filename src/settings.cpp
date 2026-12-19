#include "settings.h"
#include <stddef.h>
#include "pico/stdlib.h"
#include "pico/flash.h"

// The sectors below the last, which stays free for erratum RP2350-E10, as in the
// SDK (pico_flash_bank_instance).
static constexpr uint32_t STORE_OFFSET = PICO_FLASH_SIZE_BYTES - (Settings::SECTORS + 1) * FLASH_SECTOR_SIZE;
static_assert(LIBRARY_END <= STORE_OFFSET, "the sample library reaches the settings");

// 32-bit FNV-1a, with its standard offset basis and prime.
static constexpr uint32_t HASH_START = 2166136261u;
static uint32_t hash(
    uint32_t h,
    const void* data,
    size_t length
) {
    const uint8_t* bytes = (const uint8_t*)data;
    for (size_t i = 0; i < length; ++i) h = (h ^ bytes[i]) * 16777619u;
    return h;
}

Settings::Settings(
    Mixer& mixer,
    uint32_t rate
)
    : mixer_(mixer), delay_frames_(SAVE_DELAY_S * rate), seed_(HASH_START) {
    static_assert(VOLUME_MAX <= UINT16_MAX && WOBBLE_SPEED_MAX_S <= UINT16_MAX && FADE_MAX_MINUTES <= UINT16_MAX);

    for (uint32_t i = 0; i < mixer_.fader_count(); ++i) {
        const char* name = mixer_.fader(i).name();
        seed_ = hash(seed_, name, strlen(name) + 1);
    }

    const Record* newest = nullptr;
    for (uint32_t slot = 0; slot < SLOTS; ++slot) {
        const Record& r = stored(slot);
        if (r.check == check(r) && (!newest || r.sequence > newest->sequence)) newest = &r;
    }
    if (newest) restore(newest->state);
    saved_.state = current();
    saved_.sequence = newest ? newest->sequence : 0;
    seen_ = saved_.state;
    // With no valid record, the first save goes to slot 0 of sector 0.
    advance(newest ? newest - &stored(0) : SLOTS - 1);
}

const Settings::Record& Settings::stored(uint32_t slot) {
    return ((const Record*)(XIP_BASE + STORE_OFFSET))[slot];
}

bool Settings::blank(
    uint32_t slot,
    uint32_t count
) {
    const uint8_t* bytes = (const uint8_t*)&stored(slot);
    for (size_t i = 0; i < count * sizeof(Record); ++i) {
        if (bytes[i] != 0xFF) return false;
    }
    return true;
}

uint32_t Settings::check(const Record& record) const {
    return hash(seed_, &record, offsetof(Record, check));
}

void Settings::advance(uint32_t last) {
    uint32_t sector = last / SECTOR_SLOTS;
    // The next blank slot of the same sector; a write cut by power leaves a used one.
    for (uint32_t slot = last + 1; slot < (sector + 1) * SECTOR_SLOTS; ++slot) {
        if (blank(slot, 1)) {
            next_slot_ = slot;
            needs_erase_ = false;
            return;
        }
    }
    next_slot_ = (1 - sector) * SECTOR_SLOTS;
    needs_erase_ = !blank(next_slot_, SECTOR_SLOTS);
}

Settings::State Settings::current() const {
    State state = {};
    for (uint32_t i = 0; i < mixer_.fader_count(); ++i) {
        const Fader& fader = mixer_.fader(i);
        state.values[i] = (uint16_t)fader.value();
        if (!fader.on()) state.off |= 1u << i;
    }
    // The master (fader 0) is saved as on, so switching it never writes flash.
    state.off &= ~1u;
    for (uint32_t i = 0; i < mixer_.sample_count(); ++i) state.slots[i] = (uint8_t)mixer_.sample(i).chosen();
    return state;
}

void Settings::restore(const State& state) {
    for (uint32_t i = 0; i < mixer_.fader_count(); ++i) {
        Fader& fader = mixer_.fader(i);
        fader.set_value(state.values[i]);
        fader.set_on(!(state.off & (1u << i)));
    }
    mixer_.master().set_on(true);
    for (uint32_t i = 0; i < mixer_.sample_count(); ++i) mixer_.sample(i).choose(state.slots[i]);
}

bool Settings::update(uint32_t frames) {
    State now = current();
    if (!(now == seen_)) {
        seen_ = now;
        quiet_frames_ = 0;
        return false;
    }
    if (now == saved_.state) return false;
    quiet_frames_ += frames;
    return quiet_frames_ >= delay_frames_;
}

void Settings::write_flash(void* self) {
    Settings& s = *(Settings*)self;
    uint32_t offset = STORE_OFFSET + s.next_slot_ * sizeof(Record);
    if (s.needs_erase_) flash_range_erase(offset, FLASH_SECTOR_SIZE);
    // Programming only clears bits: 0xFF keeps the rest of the page.
    static uint8_t page[FLASH_PAGE_SIZE];
    uint32_t in_page = offset % FLASH_PAGE_SIZE;
    memset(page, 0xFF, sizeof(page));
    memcpy(page + in_page, &s.saved_, sizeof(Record));
    flash_range_program(offset - in_page, page, FLASH_PAGE_SIZE);
}

void Settings::save() {
    saved_.state = current();
    ++saved_.sequence;
    saved_.check = check(saved_);
    quiet_frames_ = 0;
    // Time-out 0: nothing to wait for (PICO_FLASH_ASSUME_CORE1_SAFE).
    hard_assert(flash_safe_execute(write_flash, this, 0) == PICO_OK);
    advance(next_slot_);
}
