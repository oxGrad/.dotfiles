# Lily58 Left OLED Debug Screen Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A FUN-layer key switches the left OLED between the WPM graph + Luna and a debug screen showing a live switch map, the last key (position, name, hex, hold time), layers, Auto Shift and the right-half link.

**Architecture:** Pure text formatting lives in a header-only `debug_fmt.h` with no QMK includes, so a host C test can check it. `debug.c` sits beside `luna.c`, holds the debug state and draws the screen; `keymap.c` calls it from `process_record_user` and `oled_task_user`, the way it calls Luna.

**Tech Stack:** QMK firmware (C, avr-gcc, ATmega32U4), QMK `keycode_string`, host `cc` for the formatting test, VIA layout JSON.

**Spec:** `docs/superpowers/specs/2026-12-09-lily58-oled-debug-screen-design.md`

## Global Constraints

- Left OLED is 32 x 128 px portrait (`OLED_ROTATION_270`), 6x8 font: 5 characters x 16 lines. Pixel coordinates are in that orientation, as in `keymap.c`.
- Flash is 28,672 bytes. The finished firmware must leave at least 2,000 bytes free (the spike with names measured 26,228).
- No `printf` family in firmware code: it pulls in about 1.5 KB on AVR. Build strings with digit math.
- Toggle key is `QK_KB_0`: in `keymap.c` FUN at matrix `[6][5]` (the Y position), and `"CUSTOM(0)"` at index 41 of `layers[3]` in both `kbd/lily58/v2.json` and `kbd/lily58/v2-6x3.json`.
- `keymap.c` and both VIA JSON files stay in sync.
- Comments say only the why the code can't show, in one line. No em dashes in comments, docs or commit messages.
- Commit messages: conventional style (`feat(keyboard): ...`), no attribution trailers or session links.
- Build: `qmk compile -kb lily58/rev1 -km v2` (overlay already configured to `~/.dotfiles/qmk`).

## Review Focus

1. A stuck switch or a long hold past 65 s: the hold time keeps counting correctly (32-bit timer) and shows `>99s`, and the screen stays awake. Pinned by the `dbg_fmt_hold` test in Task 1 and board check 4 in Task 2.
2. Debug on, screen asleep, then a key that types no letters (arrows, F keys, a modifier, the toggle itself): the screen wakes. Board check 3 in Task 2.
3. Right half unplugged or plugged back while debug is on: its map switches between dots and boxes without toggling. Board check 5 in Task 2.
4. Fast typing with debug on: no dropped or doubled keys, because only changed parts redraw. Board check 6 in Task 2.
5. Toggling off: the graph and Luna come back with no debug leftovers (graph within 1 s). Board check 7 in Task 2.

---

## File Structure

- Create `qmk/keyboards/lily58/keymaps/v2/debug_fmt.h`: header-only `static inline` text formatters, includes only `<stdint.h>`, `<stdbool.h>`, `<string.h>`.
- Create `qmk/keyboards/lily58/keymaps/v2/debug_test.c`: host test for `debug_fmt.h`. Not in `SRC`, never built into firmware.
- Create `qmk/keyboards/lily58/keymaps/v2/debug.c`: debug state, toggle, keep-awake, drawing.
- Modify `qmk/keyboards/lily58/keymaps/v2/keymap.c`: line 3 comment, line 33 FUN row, lines 46-52 `process_record_user`, lines 155-168 `oled_task_user`.
- Modify `qmk/keyboards/lily58/keymaps/v2/rules.mk`: line 12 area.
- Modify `kbd/lily58/v2.json`, `kbd/lily58/v2-6x3.json`, `CLAUDE.md` (line 62, the Firmware bullet).

---

### Task 1: Text formatters with a host test

**Files:**
- Create: `qmk/keyboards/lily58/keymaps/v2/debug_fmt.h`
- Test: `qmk/keyboards/lily58/keymaps/v2/debug_test.c`

**Interfaces:**
- Produces (all `static inline`, each writes a NUL-terminated string into `out`):
  - `void dbg_fmt_pos(char out[6], uint8_t row, uint8_t col)`: `'L'` for rows 0-4, `'R'` for 5-9, then `row % 5`, `','`, `col`.
  - `uint8_t dbg_fmt_name(char out[16], const char *name)`: copies `name` with every `"KC_"` removed, at most 15 characters, returns the length.
  - `void dbg_fmt_hex(char out[5], uint16_t kc)`: 4 uppercase hex digits.
  - `void dbg_fmt_hold(char out[6], uint32_t ms)`: right-aligned to 5 characters. Under 1000: `ms` + `"ms"`. 1000-9999: seconds with one truncated decimal + `"s"`. 10000-99999: whole seconds + `"s"`. 100000 and up: `">99s"`.
  - `void dbg_fmt_layers(char out[6], uint8_t layers)`: `'L'` then, for bits 0-3, the digit if set, `'.'` if not.
  - `void dbg_fmt_autoshift(char out[6], bool on, uint16_t timeout)`: `"AS"` or `"--"`, then the timeout right-aligned in 3 characters, capped at 999.

- [ ] **Step 1: Write the failing test**

`debug_test.c` includes `"debug_fmt.h"`, `<assert.h>`, `<string.h>`; its first line is a comment with the run command from Step 2. A helper `#define EQ(call, buf, want) do { call; assert(strcmp(buf, want) == 0); } while (0)` and these cases, then `puts("ok")`:

```c
char b[16];
EQ(dbg_fmt_pos(b, 1, 1), b, "L1,1");   EQ(dbg_fmt_pos(b, 6, 0), b, "R1,0");   EQ(dbg_fmt_pos(b, 9, 5), b, "R4,5");
assert(dbg_fmt_name(b, "LCTL_T(KC_ESC)") == 11 && !strcmp(b, "LCTL_T(ESC)"));
EQ(dbg_fmt_name(b, "S(KC_1)"), b, "S(1)");   EQ(dbg_fmt_name(b, "KC_MINS"), b, "MINS");
EQ(dbg_fmt_name(b, "LT(2,KC_A)"), b, "LT(2,A)");   EQ(dbg_fmt_name(b, "QK_KB_0"), b, "QK_KB_0");
assert(dbg_fmt_name(b, "ABCDEFGHIJKLMNOPQRST") == 15 && !strcmp(b, "ABCDEFGHIJKLMNO"));
EQ(dbg_fmt_hex(b, 0x021E), b, "021E");   EQ(dbg_fmt_hex(b, 0x0004), b, "0004");   EQ(dbg_fmt_hex(b, 0xFFFF), b, "FFFF");
EQ(dbg_fmt_hold(b, 0), b, "  0ms");     EQ(dbg_fmt_hold(b, 90), b, " 90ms");     EQ(dbg_fmt_hold(b, 999), b, "999ms");
EQ(dbg_fmt_hold(b, 1000), b, " 1.0s");  EQ(dbg_fmt_hold(b, 1234), b, " 1.2s");   EQ(dbg_fmt_hold(b, 9999), b, " 9.9s");
EQ(dbg_fmt_hold(b, 10000), b, "  10s"); EQ(dbg_fmt_hold(b, 99999), b, "  99s");  EQ(dbg_fmt_hold(b, 100000), b, " >99s");
EQ(dbg_fmt_layers(b, 0x3), b, "L01..");  EQ(dbg_fmt_layers(b, 0xF), b, "L0123");  EQ(dbg_fmt_layers(b, 0xD), b, "L0.23");
EQ(dbg_fmt_autoshift(b, true, 175), b, "AS175");  EQ(dbg_fmt_autoshift(b, false, 175), b, "--175");
EQ(dbg_fmt_autoshift(b, true, 90), b, "AS 90");   EQ(dbg_fmt_autoshift(b, true, 1000), b, "AS999");
```

- [ ] **Step 2: Run it to make sure it fails**

Run: `cd ~/.dotfiles/qmk/keyboards/lily58/keymaps/v2 && cc -std=c11 -Wall -Wextra -Werror -o "${TMPDIR:-/tmp}/debug_test" debug_test.c && "${TMPDIR:-/tmp}/debug_test"`
Expected: compile error, `debug_fmt.h: No such file or directory`.

- [ ] **Step 3: Implement the six formatters in `debug_fmt.h`**

`#pragma once`, `static inline` throughout (plain `static` warns as unused in `debug.c` under `-Werror`), no `printf`.

- [ ] **Step 4: Run the test to make sure it passes**

Run: the Step 2 command. Expected: `ok`.

- [ ] **Step 5: Commit**

```bash
git add qmk/keyboards/lily58/keymaps/v2/debug_fmt.h qmk/keyboards/lily58/keymaps/v2/debug_test.c
git commit -m "feat(keyboard): text formatters for the OLED debug screen, with a host test"
```

### Task 2: Debug screen in the firmware

**Files:**
- Create: `qmk/keyboards/lily58/keymaps/v2/debug.c`
- Modify: `qmk/keyboards/lily58/keymaps/v2/keymap.c:3,33,46-52,155-168`
- Modify: `qmk/keyboards/lily58/keymaps/v2/rules.mk:12`

**Interfaces:**
- Consumes: the six `dbg_fmt_*` functions from Task 1.
- Produces (declared at the top of `keymap.c`'s `#ifdef OLED_ENABLE` block, next to `luna_space`):
  - `void debug_record(uint16_t keycode, keyrecord_t *record)`: on press, stores keycode, `record->event.key` and `timer_read32()`; on release of that same position, freezes the hold time. Sets the keep-awake flag either way.
  - `void debug_toggle(void)`: flips on/off, `oled_clear()`, forces a full redraw next time.
  - `bool debug_on(void)`
  - `bool debug_keep_awake(void)`: true if any switch is down (`matrix_get_row` on all `MATRIX_ROWS`) or a key event arrived since the previous call; clears that flag.
  - `void render_debug(void)`

- [ ] **Step 1: `rules.mk`**

Add `SRC += debug.c` after `SRC += luna.c`, and `KEYCODE_STRING_ENABLE = yes` with the comment `# key names on the debug screen; remove for ~2.1 KB (names go blank)`.

- [ ] **Step 2: `keymap.c` hooks and toggle key**

- Line 33: the 7th entry of the FUN row (first right-half key, matrix `[6][5]`) becomes `QK_KB_0`.
- `process_record_user`: call `debug_record(keycode, record)` first, so the screen shows the toggle key too; then `if (keycode == QK_KB_0) { if (record->event.pressed) debug_toggle(); return false; }`; then the existing Luna line.
- `oled_task_user`, left branch: add `|| (debug_on() && debug_keep_awake())` to the idle-timer condition on line 160; after the sleep check, `if (debug_on()) { render_debug(); return false; }` before `render_graph()`.
- Line 3 comment: `// Left OLED: WPM graph + Luna (luna.c), or the debug screen (debug.c) on FUN + Y.`

- [ ] **Step 3: `debug.c`**

Includes `QMK_KEYBOARD_H`, `"split_util.h"` (for `is_transport_connected`), `"debug_fmt.h"`, and `"keycode_string.h"` under `#ifdef KEYCODE_STRING_ENABLE`. `render_debug` draws the spec's layout table exactly:

- `DEBUG` inverted on line 0.
- Maps: 4x4 boxes on a 5 px pitch, left half at y 10 with x = 1 + col x 5, right half at y 36 with x = 1 + (5 - col) x 5, row y = base + (row % 5) x 5. Filled = `matrix_is_on`, outline = up. Skip `[4][0]` and `[9][0]`. Right half not connected: one pixel at (x + 1, y + 1) per switch instead of a box.
- Lines 8-15: `dbg_fmt_pos`, then the name from `get_keycode_string` split into 5-character lines 9-11 (blank without `KEYCODE_STRING_ENABLE`), `dbg_fmt_hex`, `dbg_fmt_hold` (live while held, frozen after release), `dbg_fmt_layers(layer_state | default_layer_state)`, `dbg_fmt_autoshift(get_autoshift_state(), get_generic_autoshift_timeout())`. Pad each line to 5 characters so a shorter string erases a longer one.
- Redraw only what changed, comparing against static copies: the matrix rows and link state (map), a press counter (last-key lines), the hold string (line 13), layers and Auto Shift strings. The full-redraw flag from `debug_toggle` overrides all.

- [ ] **Step 4: Build and check the size**

Run: `qmk compile -kb lily58/rev1 -km v2 2>&1 | grep -E 'error|warning|firmware size'`
Expected: no `error` or `warning` lines, and `The firmware size is fine - N/28672` with N at most 26,672.

- [ ] **Step 5: Re-run the Task 1 test**

Run: the Task 1 Step 2 command. Expected: `ok`.

- [ ] **Step 6: Commit**

```bash
git add qmk/keyboards/lily58/keymaps/v2/debug.c qmk/keyboards/lily58/keymaps/v2/keymap.c qmk/keyboards/lily58/keymaps/v2/rules.mk
git commit -m "feat(keyboard): left OLED debug screen on FUN + Y"
```

- [ ] **Step 7: Board checks (the user, after `just recipes qmk flash` on the left half)**

The agent can't flash; list these in the hand-off for the user:
1. FUN + Y shows the debug screen; again brings back graph and Luna.
2. SYM + Q held: map shows both keys filled, `L1,1`, `S(1)`, `021E`, hold counting up, `L01..`.
3. Wait past 30 s for sleep, then press an arrow key on NUM: the screen wakes.
4. Hold any key 15 s: screen stays on, hold reads `  15s`.
5. Unplug the TRRS cable: right map turns to dots; plug back: boxes return.
6. Type a fast paragraph with debug on: nothing dropped or doubled.
7. Toggle off: no debug leftovers; the graph box is back within 1 s.

### Task 3: VIA layouts and docs

**Files:**
- Modify: `kbd/lily58/v2.json`, `kbd/lily58/v2-6x3.json` (index 41 of `layers[3]`)
- Modify: `CLAUDE.md:62`

**Interfaces:**
- Consumes: `QK_KB_0` at FUN `[6][5]` from Task 2.

- [ ] **Step 1: Write the check and see it fail**

Run: `cd ~/.dotfiles && python3 -c "import json; [print(f, json.load(open(f))['layers'][3][41]) for f in ('kbd/lily58/v2.json','kbd/lily58/v2-6x3.json')]"`
Expected now: both print `KC_NO`.

- [ ] **Step 2: Set both to `"CUSTOM(0)"`**

Edit only that one string in each file; keep the files' existing formatting.

- [ ] **Step 3: Run the check again**

Expected: both print `CUSTOM(0)`, and `git diff --stat kbd/` shows 1 line changed per file.

- [ ] **Step 4: `CLAUDE.md`**

In the Firmware bullet (line 62), after the right-OLED description, add: FUN + Y (VIA `CUSTOM(0)`) switches the left OLED to a debug screen: live map of every switch (dots if the right half is cut off), last key's position, name, hex code and hold time, active layers and Auto Shift; off at power-up.

- [ ] **Step 5: Commit**

```bash
git add kbd/lily58/v2.json kbd/lily58/v2-6x3.json CLAUDE.md
git commit -m "feat(keyboard): debug toggle in the VIA layouts, documented"
```
