// User input: the joystick and keys of the screen board, and the BOOTSEL button.
// The keys and joystick: "Use" in README.md. BOOTSEL cycles the modes below: all
// on, samples only (to compare their levels), and off.
#pragma once
#include <stdint.h>
#include "mixer.h"

class Controls {
public:
    Controls(
        Mixer& mixer,
        uint32_t rate
    );

    // Call after each mixed block, with its frame count.
    void update(uint32_t frames);

    // The page to show, and the index of the selected column on it.
    uint32_t page() const { return page_; }
    uint32_t selected() const { return selected_[page_]; }

    // True while the display should be lit.
    bool lit() const { return lit_; }

private:
    // In the order of the pins in controls.cpp.
    enum Button { POWER, SAMPLES, ANIMATION, VOLUMES, PRESS, UP, DOWN, LEFT, RIGHT, BUTTON_COUNT };
    enum class Mode { ALL, SAMPLES, OFF };

    // The mode the switches match: OFF if the master is off, SAMPLES if a
    // generator is off, else ALL.
    Mode mode() const;

    void poll_screen_board();
    // The joystick and top key on the samples page.
    void browse(const bool (&press)[BUTTON_COUNT]);
    void show(uint32_t page);
    // True on a new press, and again while held, for up and down.
    bool fired(Button button);
    void poll_bootsel();
    void apply(Mode mode);

    Mixer& mixer_;
    const uint32_t poll_frames_;
    uint32_t elapsed_ = 0;
    uint32_t polls_ = 0;
    uint32_t held_[BUTTON_COUNT] = {}; // polls each button has been down
    uint32_t page_ = 0;
    uint32_t selected_[PAGE_COUNT] = {};
    uint32_t idle_polls_ = 0;
    bool lit_ = true;
    bool wait_release_ = false; // the press that changed the light is still down
    bool bootsel_was_pressed_ = false;
};
