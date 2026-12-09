// Left OLED debug screen, toggled by QK_KB_0 (FUN + Y): live map of every switch, the last
// key (position, name, hex code, hold time), layers, Auto Shift and the right-half link.
// Runs on the USB (left) half, which sees the whole matrix. Off at power-up.
#include QMK_KEYBOARD_H
#include <string.h>
#include "split_util.h"
#include "debug_fmt.h"
#ifdef KEYCODE_STRING_ENABLE
#    include "keycode_string.h"
#endif

static bool     on, redraw_all, awake, holding;
static uint16_t last_kc;
static keypos_t last_pos;
static uint32_t press_time, hold_ms;

// When the switch moved: tap-hold keys like Ctrl/Esc reach process_record_user late.
static uint32_t event_time(keyrecord_t *record) {
    return timer_read32() - TIMER_DIFF_16(timer_read(), record->event.time);
}

void debug_screen_record(uint16_t keycode, keyrecord_t *record) {
    awake = true;
    if (record->event.pressed) {
        last_kc    = keycode;
        last_pos   = record->event.key;
        press_time = event_time(record);
        holding    = true;
    } else if (holding && KEYEQ(record->event.key, last_pos)) {
        hold_ms = event_time(record) - press_time;
        holding = false;
    }
}

void debug_screen_toggle(void) {
    on         = !on;
    redraw_all = true;
    oled_clear();
}

bool debug_screen_on(void) {
    return on;
}

// True while any switch is down or a key event came in since the last call.
bool debug_screen_keep_awake(void) {
    bool any = awake;
    awake    = false;
    for (uint8_t r = 0; r < MATRIX_ROWS && !any; r++) any = matrix_get_row(r);
    return any;
}

// One 5-character text line, space-padded so a shorter string erases a longer one.
static void line(uint8_t n, const char *s, bool invert) {
    char buf[6] = "     ";
    memcpy(buf, s, strnlen(s, 5));
    oled_set_cursor(0, n);
    oled_write(buf, invert);
}

// 4x4 px per switch on a 5 px pitch: filled = down, outline = up, one dot = half not connected.
static void draw_map(bool link) {
    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        bool right = r >= MATRIX_ROWS / 2;
        for (uint8_t c = 0; c < MATRIX_COLS; c++) {
            if (c == 0 && r % 5 == 4) continue;  // [4][0] and [9][0] have no switch
            uint8_t x = 1 + (right ? 5 - c : c) * 5, y = (right ? 36 : 10) + r % 5 * 5;
            bool    live = link || !right, down = matrix_is_on(r, c);
            for (uint8_t i = 0; i < 4; i++) {
                for (uint8_t j = 0; j < 4; j++) {
                    oled_write_pixel(x + i, y + j, live ? down || i % 3 == 0 || j % 3 == 0 : i == 1 && j == 1);
                }
            }
        }
    }
}

// Text lines are rewritten every frame (QMK calls this every 50 ms on a split board) and the
// OLED driver sends only bytes that changed; the map, the slow part, redraws only on change.
void render_debug_screen(void) {
    static matrix_row_t rows[MATRIX_ROWS];
    static bool         last_link;
    char                s[16];

    line(0, "DEBUG", true);
    bool link = is_transport_connected(), map = redraw_all || link != last_link;
    redraw_all = false;
    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        if (matrix_get_row(r) != rows[r]) {
            rows[r] = matrix_get_row(r);
            map     = true;
        }
    }
    if (map) {
        last_link = link;
        draw_map(link);
    }

    dbg_fmt_pos(s, last_pos.row, last_pos.col);
    line(8, s, false);
#ifdef KEYCODE_STRING_ENABLE
    uint8_t n = dbg_fmt_name(s, get_keycode_string(last_kc));
#else
    uint8_t n = 0;
#endif
    for (uint8_t i = 0; i < 3; i++) line(9 + i, i * 5 < n ? s + i * 5 : "", false);
    dbg_fmt_hex(s, last_kc);
    line(12, s, false);
    dbg_fmt_hold(s, holding ? timer_read32() - press_time : hold_ms);
    line(13, s, false);
    dbg_fmt_layers(s, layer_state | default_layer_state);
    line(14, s, false);
    dbg_fmt_autoshift(s, get_autoshift_state(), get_generic_autoshift_timeout());
    line(15, s, false);
}
