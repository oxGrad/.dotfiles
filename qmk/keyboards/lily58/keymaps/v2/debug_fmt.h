// Text for the debug screen (debug.c): 5 characters per OLED line. No QMK includes, so
// debug_test.c checks it on the host. No printf: it costs about 1.5 KB of flash on AVR.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// Writes n right-aligned into out[0..width), spaces in front. 16-bit: 32-bit division is slow and big on AVR.
static inline void dbg_put_num(char *out, uint8_t width, uint16_t n) {
    memset(out, ' ', width);
    do {
        out[--width] = '0' + n % 10;
        n /= 10;
    } while (n && width);
}

// "L1,1": half (rows 0-4 left, 5-9 right), row within the half, column.
static inline void dbg_fmt_pos(char out[6], uint8_t row, uint8_t col) {
    out[0] = row >= 5 ? 'R' : 'L';
    out[1] = '0' + row % 5;
    out[2] = ',';
    out[3] = '0' + col;
    out[4] = 0;
}

// The keycode's name without "KC_", at most 15 characters (three OLED lines).
static inline uint8_t dbg_fmt_name(char out[16], const char *name) {
    uint8_t n = 0;
    while (*name && n < 15) {
        if (!strncmp(name, "KC_", 3)) {
            name += 3;
            continue;
        }
        out[n++] = *name++;
    }
    out[n] = 0;
    return n;
}

static inline void dbg_fmt_hex(char out[5], uint16_t kc) {
    for (uint8_t i = 0; i < 4; i++) {
        uint8_t d = (kc >> (12 - 4 * i)) & 0xF;
        out[i]    = d < 10 ? '0' + d : 'A' + d - 10;
    }
    out[4] = 0;
}

// "212ms", " 1.2s", "  15s", " >99s".
static inline void dbg_fmt_hold(char out[6], uint32_t ms) {
    if (ms < 1000) {
        dbg_put_num(out, 3, (uint16_t)ms);
        out[3] = 'm';
        out[4] = 's';
    } else if (ms < 10000) {
        uint16_t m = ms;
        out[0]     = ' ';
        out[1]     = '0' + m / 1000;
        out[2]     = '.';
        out[3]     = '0' + m / 100 % 10;
        out[4]     = 's';
    } else if (ms < 100000) {
        dbg_put_num(out, 4, (uint16_t)(ms / 1000));
        out[4] = 's';
    } else {
        memcpy(out, " >99s", 5);
    }
    out[5] = 0;
}

// "L01..": layers 0-3, the digit if on, '.' if off.
static inline void dbg_fmt_layers(char out[6], uint8_t layers) {
    out[0] = 'L';
    for (uint8_t i = 0; i < 4; i++) out[1 + i] = (layers >> i) & 1 ? '0' + i : '.';
    out[5] = 0;
}

// "AS175" when Auto Shift is on, "--175" when off; the timeout caps at 999.
static inline void dbg_fmt_autoshift(char out[6], bool on, uint16_t timeout) {
    out[0] = on ? 'A' : '-';
    out[1] = on ? 'S' : '-';
    dbg_put_num(out + 2, 3, timeout > 999 ? 999 : timeout);
    out[5] = 0;
}
