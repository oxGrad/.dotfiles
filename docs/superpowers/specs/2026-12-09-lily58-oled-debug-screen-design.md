# Lily58 left OLED debug screen: design

Date: 2026-12-09
Status: approved (pending implementation plan)

## Intent

A key that switches the left OLED from the WPM graph and Luna to a debug screen,
so that when a key misbehaves you can see what the board thinks is happening
without a computer tool. Nothing has gone wrong yet; this is so the screen is
there when something does. Mockup: the three frames reviewed on 2026-12-09
(SYM + Q held, `-` held 212 ms, right half cut off).

## Goals

- See the keys pressed right now, on both halves, as a map of every switch.
- See the last key pressed: its position, its name, its hex code and how long it
  was held.
- See the state that explains odd behavior: active layers, Auto Shift, and
  whether the right half is connected.

## Non-goals

- A history of keys typed (a key log).
- Console output over USB (`qmk console`).
- Any change to the right OLED.
- Remembering the toggle across unplugging: debug is always off at power-up.
- The firmware build date (noted as a possible extra, not built now).

## Anti-goals

- Slowing down key scanning or typing. The screen redraws only what changed.
- Breaking the graph, Luna or the 30 s sleep when debug is off.
- Using up the flash: key names must stay removable with one line in `rules.mk`.

## Constraints

- Left OLED: 32 x 128 px portrait, 6x8 font = 5 characters x 16 lines.
- ATmega32U4: 28,672 bytes of flash. Today 23,324; a throwaway build of this
  screen with key names measured 26,228 (2,444 free); codes only, 24,136.
- The USB (left) half processes every key from both halves, so it sees the whole
  matrix (`matrix_is_on`), the layers and the link state (`is_transport_connected`).
- `keymap.c`, `kbd/lily58/v2.json` and `kbd/lily58/v2-6x3.json` stay in sync.

## Approaches

1. **A `debug.c` beside `luna.c`** (picked, my call): `keymap.c` calls into it from
   `process_record_user` and `oled_task_user`, the way it already calls Luna.
   Keeps `keymap.c` about layers and the existing screens.
2. Inline in `keymap.c`: one file fewer, but `keymap.c` mixes the layout with
   another ~100 lines of drawing.
3. QMK's USB console instead of the OLED: richer output, but needs a computer
   running `qmk console`, costs flash for the console, and isn't on the keyboard.
   Dropped.

## Design

**Toggle key**: `QK_KB_0` on FUN at the Y position (matrix `[6][5]`, JSON index 41
of layer 3, `KC_NO` today in both layouts). VIA shows it as `CUSTOM(0)` on its
Custom tab and saves it in the JSON as `CUSTOM(0)`. Each press flips debug on or
off and clears the screen; the key itself sends nothing to the computer. The
Lily58 board code uses no `QK_KB` keycodes, so the range is free.

**Screen layout** (pixels in the portrait orientation the code already uses):

| y | Content |
|---|---|
| 0-7 | `DEBUG`, inverted |
| 10-33 | left-half map: 5 rows x 6 columns of 4x4 px boxes on a 5 px pitch, x = 1 + col x 5 |
| 36-59 | right-half map, columns mirrored (x = 1 + (5 - col) x 5) so it looks like the right hand |
| line 8 | position of the last key: half and row within the half, then column (`L1,1`, `R1,0`) |
| lines 9-11 | its name from `get_keycode_string()` with every `KC_` removed, 5 characters per line, up to 15 |
| line 12 | its keycode as 4 hex digits (`021E`) |
| line 13 | how long it was held, in ms; counts up while held, stays after release |
| line 14 | layers 0-3: `L` then the digit if on, `.` if off (`L01..`) |
| line 15 | Auto Shift: `AS` if on, `--` if off, then the timeout (`AS175`) |

- Map boxes: filled = switch down now, outline = up. The two matrix spots with no
  switch (`[4][0]`, `[9][0]`) are not drawn.
- Right half not connected: its map draws one dot per switch instead of boxes.
- The last-key fields are recorded in `process_record_user` before anything else
  handles the key, so they show the keycode the layer resolved (`S(KC_1)` on SYM,
  `LCTL_T(KC_ESC)` on the home row), including the toggle key itself.

**Sleep**: same 30 s timeout as today. While debug is on, any key event and any
switch still down count as activity, so a stuck switch keeps the screen on.

**Redraws**: only what changed: the map when the matrix or link state changes,
the last-key lines on a key event, the hold time while a key is held, the layer
and Auto Shift lines when they change.

**Flash**: `KEYCODE_STRING_ENABLE = yes` in `rules.mk`, with a comment that
removing it drops the names (lines 9-11 go blank) and frees about 2.1 KB.

**Docs**: `CLAUDE.md` (keyboard section: the debug toggle and what the screen
shows) and the header comment in `keymap.c`.

## Left to the builder

- Hold times over 999 ms: a format that fits 5 characters (for example `1.2s`).
- How the graph handles the seconds it was hidden (a gap is fine).
- How often the hold time redraws while a key is held.
