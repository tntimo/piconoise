#include "screen.h"
#include <stdio.h>
#include "tuning.h"

// Greens and grey on black, little blue light for a bedside.
static constexpr uint16_t BACKGROUND = rgb(0, 0, 0);
static constexpr uint16_t LIT = rgb(40, 190, 80);
static constexpr uint16_t DIM = rgb(90, 90, 90);
static constexpr uint16_t TRACK = rgb(12, 36, 18);
static constexpr uint16_t TEXT = rgb(120, 180, 130);
static constexpr uint16_t SELECTION = rgb(190, 255, 190);

// The board's four keys line up with the centres of the four quarters of the
// screen, where Waveshare's demo draws them.
static constexpr int KEY_COUNT = 4;
static constexpr int KEY_SPACING = LCD_SIZE / KEY_COUNT;

// Vertical layout of a bar column. The other faders scale to the height of a
// volume bar.
static constexpr int BAR_TOP = 12;
static constexpr int BAR_H = 3 * VOLUME_MAX;
static constexpr int BAR_BOTTOM = BAR_TOP + BAR_H;
static constexpr int VALUE_Y = BAR_BOTTOM + 10;
static constexpr int FRAME_BOTTOM = LCD_SIZE - Screen::FRAME_MARGIN;
static_assert(VALUE_Y + CHAR_H <= FRAME_BOTTOM - Screen::FRAME_LINE, "VOLUME_MAX makes the bars too tall");

// Horizontal layout, from the left of a column: the label, then the bar.
static constexpr int NAME_X = 6;
static constexpr int BAR_X = NAME_X + CHAR_H + 3;
// The thin bar of the level playing now, in the margin, touching the bar, with a
// gap before the frame.
static constexpr int PLAYING_W = 2;
static constexpr int BAR_RIGHT_MARGIN = PLAYING_W + 3 + Screen::FRAME_MARGIN + Screen::FRAME_LINE;

// The icon of each key, top to bottom.
static constexpr const Icon* LEGENDS[KEY_COUNT] = {&POWER_ICON, &NOTE_ICON, &ANIMATION_ICON, &BARS_ICON};

// A list: the channel name, then one row per filled slot, each a line of text with
// room for the frame and a gap.
static constexpr int ROW_TOP = BAR_TOP + CHAR_H + 12;
static constexpr int ROW_H = CHAR_H + 12;
static constexpr uint32_t MAX_ROWS = LOOP_SLOTS > STINGER_SLOTS ? LOOP_SLOTS : STINGER_SLOTS;
static_assert(ROW_TOP + MAX_ROWS * ROW_H <= LCD_SIZE, "too many slots for the screen");

static void draw_icon(
    int x,
    int y,
    const Icon& icon
) {
    for (int row = 0; row < ICON_SIZE; ++row) {
        for (int column = 0; column < ICON_SIZE; ++column) {
            if (icon[row][column] != '#') continue;
            lcd_fill(x + column * TEXT_SCALE, y + row * TEXT_SCALE, TEXT_SCALE, TEXT_SCALE, TEXT);
        }
    }
}

// Draws text centred in the width w from x.
static void draw_centred(
    int x,
    int w,
    int y,
    const char* text,
    uint16_t color,
    uint16_t background = BACKGROUND
) {
    lcd_text(x + (w - lcd_text_width(text)) / 2, y, text, color, background);
}

// The outline of a selection, or its removal in the background colour.
static void draw_frame(
    int x,
    int y,
    int w,
    int h,
    uint16_t color
) {
    lcd_fill(x, y, w, Screen::FRAME_LINE, color);
    lcd_fill(x, y + h - Screen::FRAME_LINE, w, Screen::FRAME_LINE, color);
    lcd_fill(x, y, Screen::FRAME_LINE, h, color);
    lcd_fill(x + w - Screen::FRAME_LINE, y, Screen::FRAME_LINE, h, color);
}

Screen::Screen(Mixer& mixer)
    : mixer_(mixer) {}

void Screen::init(
    uint32_t page,
    uint32_t selected
) {
    lcd_init();
    lcd_fill(0, 0, LCD_SIZE, LCD_SIZE, BACKGROUND);
    for (int key = 0; key < KEY_COUNT; ++key) draw_key(key, *LEGENDS[key]);
    tick_shown_ = false;
    while (update(page, selected)) {}
    set_light(true);
}

void Screen::set_light(bool on) {
    lcd_backlight(on);
}

bool Screen::update(
    uint32_t page_index,
    uint32_t selected
) {
    bool samples = page_index == SAMPLES_PAGE;
    if (samples != tick_shown_) {
        draw_key(0, samples ? TICK_ICON : *LEGENDS[0]);
        tick_shown_ = samples;
        // What the other kind of page drew is forgotten, so it is redrawn.
        for (Look& look : shown_) look = {};
        for (List& list : lists_) list = {};
        return true;
    }
    if (samples) return update_lists();
    FaderPage page = mixer_.page(page_index);
    // Columns beyond this page are forgotten, so they are redrawn on return.
    for (uint32_t i = page.count; i < MAX_BARS; ++i) shown_[i] = {};
    for (uint32_t i = 0; i < page.count; ++i) {
        const Fader& fader = mixer_.fader(page.first + i);
        bool audible = fader.on() && mixer_.master().on();
        uint32_t index = page.first + i;
        Look now = {
            &fader, fader.level(), mixer_.playing_level(index), mixer_.animated(index), fader.on(), audible,
            i == selected,
        };
        if (now == shown_[i]) continue;
        draw_bar(i, page.count, now);
        shown_[i] = now;
        return true;
    }
    return false;
}

void Screen::draw_key(
    int key,
    const Icon& icon
) {
    int size = ICON_SIZE * TEXT_SCALE;
    int x = (LEGEND_W - size) / 2;
    int y = key * KEY_SPACING + (KEY_SPACING - size) / 2;
    lcd_fill(x, y, size, size, BACKGROUND);
    draw_icon(x, y, icon);
}

Screen::Column Screen::column(
    uint32_t i,
    uint32_t count,
    bool clear
) {
    int w = BARS_W / (int)count;
    int x = LEGEND_W + (int)i * w;
    if (clear) lcd_fill(x, 0, i + 1 == count ? LCD_SIZE - x : w, LCD_SIZE, BACKGROUND);
    return {x, w};
}

bool Screen::update_lists() {
    for (uint32_t i = 0; i < mixer_.sample_count(); ++i) {
        const SampleSource& source = mixer_.sample(i);
        List now = {&source, source.chosen(), mixer_.previewed() == &source ? source.loaded() : NONE};
        if (now == lists_[i]) continue;
        draw_list(i, now);
        lists_[i] = now;
        return true;
    }
    return false;
}

void Screen::draw_list(
    uint32_t i,
    const List& look
) {
    const List& shown = lists_[i];
    bool fresh = look.source != shown.source;
    auto [x, column_w] = column(i, mixer_.sample_count(), fresh);
    draw_centred(x, column_w, BAR_TOP, look.source->name(), look.cursor != NONE ? SELECTION : TEXT);

    // The chosen sample is filled, the previewed one framed.
    SampleKind kind = look.source->kind();
    int y = ROW_TOP;
    for (uint32_t slot = 0; slot < slot_count(kind); ++slot) {
        const SlotHeader* header = sample_slot(kind, slot);
        if (!header) continue;
        bool changed = fresh || (slot == look.chosen) != (slot == shown.chosen)
            || (slot == look.cursor) != (slot == shown.cursor);
        if (!changed) {
            y += ROW_H;
            continue;
        }
        int frame_x = x + FRAME_MARGIN;
        int frame_w = column_w - 2 * FRAME_MARGIN;
        uint16_t fill = slot == look.chosen ? LIT : BACKGROUND;
        lcd_fill(frame_x, y, frame_w, ROW_H, fill);
        draw_frame(frame_x, y, frame_w, ROW_H, slot == look.cursor ? SELECTION : fill);
        draw_centred(
            x, column_w, y + (ROW_H - CHAR_H) / 2, header->name, slot == look.chosen ? BACKGROUND : TEXT, fill
        );
        y += ROW_H;
    }
}

void Screen::draw_bar(
    uint32_t i,
    uint32_t count,
    const Look& look
) {
    // Cleared when another fader was there.
    auto [x, column_w] = column(i, count, look.fader != shown_[i].fader);

    draw_frame(
        x + FRAME_MARGIN, FRAME_MARGIN, column_w - 2 * FRAME_MARGIN, FRAME_BOTTOM - FRAME_MARGIN,
        look.selected ? SELECTION : BACKGROUND
    );

    lcd_text_up(x + NAME_X, BAR_BOTTOM, look.fader->name(), look.selected ? SELECTION : TEXT, BACKGROUND);

    int bar_w = column_w - BAR_X - BAR_RIGHT_MARGIN;
    int max = look.fader->range().max;
    int filled = look.level * BAR_H / max;
    uint16_t fill = look.audible ? LIT : DIM;
    lcd_fill(x + BAR_X, BAR_TOP, bar_w, BAR_H - filled, TRACK);
    lcd_fill(x + BAR_X, BAR_BOTTOM - filled, bar_w, filled, fill);

    // The level playing now, as a thin bar right against the bar, on the same track.
    // It is pale while an animation moves it, else it is the bar's colour.
    int playing_x = x + BAR_X + bar_w;
    int playing = look.playing * BAR_H / max;
    lcd_fill(playing_x, BAR_TOP, PLAYING_W, BAR_H - playing, TRACK);
    lcd_fill(playing_x, BAR_BOTTOM - playing, PLAYING_W, playing, look.animated ? SELECTION : fill);

    char value[sizeof(OFF_TEXT)];
    if (look.on) snprintf(value, sizeof(value), "%d", look.level * look.fader->range().unit);
    // Clears the width of the longest value before the new one.
    int widest = lcd_text_width(OFF_TEXT);
    lcd_fill(x + (column_w - widest) / 2, VALUE_Y, widest, CHAR_H, BACKGROUND);
    draw_centred(x, column_w, VALUE_Y, look.on ? value : OFF_TEXT, look.audible ? TEXT : DIM);
}
