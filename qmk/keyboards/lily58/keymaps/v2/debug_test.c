// cc -std=c11 -Wall -Wextra -Werror -o "${TMPDIR:-/tmp}/debug_test" debug_test.c && "${TMPDIR:-/tmp}/debug_test"
// Host test for the debug screen's text (debug_fmt.h). Not part of the firmware build.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "debug_fmt.h"

#define EQ(call, buf, want)                \
    do {                                   \
        call;                              \
        assert(strcmp(buf, want) == 0);    \
    } while (0)

int main(void) {
    char b[16];

    EQ(dbg_fmt_pos(b, 1, 1), b, "L1,1");
    EQ(dbg_fmt_pos(b, 6, 0), b, "R1,0");
    EQ(dbg_fmt_pos(b, 9, 5), b, "R4,5");

    assert(dbg_fmt_name(b, "LCTL_T(KC_ESC)") == 11 && !strcmp(b, "LCTL_T(ESC)"));
    EQ(dbg_fmt_name(b, "S(KC_1)"), b, "S(1)");
    EQ(dbg_fmt_name(b, "KC_MINS"), b, "MINS");
    EQ(dbg_fmt_name(b, "LT(2,KC_A)"), b, "LT(2,A)");
    EQ(dbg_fmt_name(b, "QK_KB_0"), b, "QK_KB_0");
    assert(dbg_fmt_name(b, "ABCDEFGHIJKLMNOPQRST") == 15 && !strcmp(b, "ABCDEFGHIJKLMNO"));

    EQ(dbg_fmt_hex(b, 0x021E), b, "021E");
    EQ(dbg_fmt_hex(b, 0x0004), b, "0004");
    EQ(dbg_fmt_hex(b, 0xFFFF), b, "FFFF");

    EQ(dbg_fmt_hold(b, 0), b, "  0ms");
    EQ(dbg_fmt_hold(b, 90), b, " 90ms");
    EQ(dbg_fmt_hold(b, 999), b, "999ms");
    EQ(dbg_fmt_hold(b, 1000), b, " 1.0s");
    EQ(dbg_fmt_hold(b, 1234), b, " 1.2s");
    EQ(dbg_fmt_hold(b, 9999), b, " 9.9s");
    EQ(dbg_fmt_hold(b, 10000), b, "  10s");
    EQ(dbg_fmt_hold(b, 99999), b, "  99s");
    EQ(dbg_fmt_hold(b, 100000), b, " >99s");

    EQ(dbg_fmt_layers(b, 0x3), b, "L01..");
    EQ(dbg_fmt_layers(b, 0xF), b, "L0123");
    EQ(dbg_fmt_layers(b, 0xD), b, "L0.23");

    EQ(dbg_fmt_autoshift(b, true, 175), b, "AS175");
    EQ(dbg_fmt_autoshift(b, false, 175), b, "--175");
    EQ(dbg_fmt_autoshift(b, true, 90), b, "AS 90");
    EQ(dbg_fmt_autoshift(b, true, 1000), b, "AS999");

    puts("ok");
    return 0;
}
