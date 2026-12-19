// What the screen shows: the legends of the four keys down the left edge, and one
// vertical bar per fader of a page, with its label and value, or on the samples
// page one list of sample names per sample channel.
#pragma once
#include <stdint.h>
#include "icons.h"
#include "lcd.h"
#include "mixer.h"

class Screen {
public:
    // Shown as the value of a fader that is off.
    static constexpr char OFF_TEXT[] = "OFF";
    // Selection frame of a bar column: gap to the column edges, which keeps
    // neighbouring columns apart, and line width, readable on the small screen.
    static constexpr int FRAME_MARGIN = 1;
    static constexpr int FRAME_LINE = 2;
    // Width of the key legends: an icon and a margin on each side.
    static constexpr int LEGEND_W = ICON_SIZE * TEXT_SCALE + 2 * 5;
    static constexpr int BARS_W = LCD_SIZE - LEGEND_W;
    // Narrowest column: the width of a text inside the selection frame.
    static constexpr int FRAMING_W = 2 * (FRAME_MARGIN + FRAME_LINE) - TEXT_SCALE;
    // A bar column holds OFF_TEXT, a list the longest sample name. Their sizes
    // count the terminating zero.
    static constexpr int MIN_COLUMN_W = (sizeof(OFF_TEXT) - 1) * CHAR_W + FRAMING_W;
    static constexpr uint32_t MAX_BARS = BARS_W / MIN_COLUMN_W;
    static constexpr int MIN_LIST_W = (SLOT_NAME_BYTES - 1) * CHAR_W + FRAMING_W;
    static constexpr uint32_t MAX_LISTS = BARS_W / MIN_LIST_W;

    // A page has at most MAX_BARS faders. The bars are dimmed while the master is off.
    explicit Screen(Mixer& mixer);

    // Sets up the display and draws everything. Blocks: call before audio starts.
    void init(
        uint32_t page,
        uint32_t selected
    );

    void set_light(bool on);

    // Redraws at most one changed legend set, bar or list. False when none
    // changed. Unmeasured: by the pixel count, about 20 ms for a bar of another
    // page and twice that for a list, less otherwise.
    bool update(
        uint32_t page,
        uint32_t selected
    );

private:
    // What a bar looks like.
    struct Look {
        const Fader* fader;
        int level;
        int playing; // the level playing now, 0 when off
        bool animated; // an animation acts on this bar
        bool on;
        bool audible; // on, and the master is on
        bool selected;
        bool operator==(const Look& o) const {
            return fader == o.fader && level == o.level && playing == o.playing && animated == o.animated
                && on == o.on && audible == o.audible && selected == o.selected;
        }
    };

    // What a list looks like.
    struct List {
        const SampleSource* source;
        uint32_t chosen;
        uint32_t cursor; // the previewed slot, or NONE
        bool operator==(const List& o) const {
            return source == o.source && chosen == o.chosen && cursor == o.cursor;
        }
    };
    static constexpr uint32_t NONE = UINT32_MAX;

    // The icon of a key, over the one there. The top key confirms (a tick) on the
    // samples page, else switches.
    void draw_key(
        int key,
        const Icon& icon
    );
    // The place of column i of count. When clear, empties it, and what is right of
    // the last one.
    struct Column {
        int x;
        int w;
    };
    static Column column(
        uint32_t i,
        uint32_t count,
        bool clear
    );
    bool update_lists();
    void draw_list(
        uint32_t i,
        const List& look
    );
    // Draws look in column i of count, over what shown_[i] says is there.
    void draw_bar(
        uint32_t i,
        uint32_t count,
        const Look& look
    );

    Mixer& mixer_;
    Look shown_[MAX_BARS] = {};
    List lists_[MAX_LISTS] = {};
    bool tick_shown_ = false;
};
