# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Dotfiles Manager

This repo uses [**knot**](github.com/oxGrad/knot) (dotfiles manager) configured via `Knotfile`. Each top-level directory is a package that gets symlinked to its `target` path.

```
knot tie --all       # symlink all packages
knot tie <package>   # symlink a single package
knot status          # preview what would change
```

Some packages are OS-conditional (e.g. `sway`, `waybar`, `wlogout`, `wofi`, `swaync` are Linux-only; `yabai` is macOS-only).

## Package Installation

```
just install         # install base packages (Fedora, dnf)
make install-fonts   # copy fonts from assets/fonts/ to /usr/local/share/fonts/
make clean-nvim      # wipe neovim state/cache (useful when plugins break)
```

## Architecture

Each directory maps to a tool's config and is symlinked by knot:

| Directory   | Target              | Notes                                 |
| ----------- | ------------------- | ------------------------------------- |
| `nvim/`     | `~/.config/nvim`    | LazyVim-based config                  |
| `zsh/`      | `~/`                | `.zshrc`, `.zsh_aliases`, `.zsh_path` |
| `tmux/`     | `~/`                | `.tmux.conf`                          |
| `starship/` | `~/.config`         | `starship.toml`                       |
| `kitty/`    | `~/.config/kitty`   | terminal config                       |
| `ghostty/`  | `~/.config/ghostty` | terminal config                       |
| `k9s/`      | `~/.config/k9s`     | Kubernetes TUI                        |
| `sway/`     | `~/.config/sway`    | Linux WM (Wayland)                    |
| `waybar/`   | `~/.config/waybar`  | status bar for sway                   |
| `swaync/`   | `~/.config/swaync`  | notification center                   |

## Theme & Design System

Everything is themed **Monokai** (dark base `#272822`, text `bonewhite #faf9f6`):

- `waybar/colors.css` — canonical palette. Monokai hex values under Catppuccin-style names (`base`, `surface0-2`, `overlay0-2`, plus accents like `green #a6e22e`, `pink/red #f92672`, `sky #66d9ef`, `mauve #ae81ff`, `yellow #e2e22e`). Change colors here, not in `style.css`.
- `waybar/style.css` — "floating islands" bar: transparent window, rounded pill modules on `alpha(@base, 0.92)`. Design rule: **neutral `bonewhite` text everywhere; accent color only signals state** (charging, warning, critical, muted, disconnected).
- `starship/starship.toml` — capsule/powerline prompt built to visually match waybar; palette duplicated in `[palettes.monokai]` (keep in sync with `waybar/colors.css`).
- `swaync/style.css` — imports `waybar/colors.css`; control center follows the same island style (13px radius, `alpha(@base, 0.92)`, neutral text, color = state).
- `nvim/lua/plugins/monokai.lua` — `monokai-pro.nvim` with transparent background.
- `tmux/.tmux.conf` — `tmux-monokai-pro` plugin.

Font is JetBrains Mono / JetBrainsMono Nerd Font across terminals, waybar, and prompt.

## Keyboard & Modifiers

`kbd/lily58/` holds the VIA layouts. `v2.json` is the current one for a Lily58 split keyboard (load it in VIA); `v1.json` is the previous v1 layout, kept for reverting. `v2-6x3.json` is a VIA-only trial of a 6x3 Corne on the Lily: v2 with every Lily-only base key blanked (`KC_NO`: number row, outer thumbs, inner keys; Print Screen and `=` stay on FUN and SYM) and Alt moved to hold-Enter (`MT(MOD_LALT,KC_ENT)`), plus NUM on hold-Space (`LT(2,KC_SPC)`) so the right hand can use the arrows without its own thumb holding NUM; the right NUM key stays for numbers and FUN; Sleep (`KC_SLEP`) is on FUN + `\`. `keymap.c` still has the full v2 base, so a flash of a build from another day brings it back. Keybindings across tools are designed around it:

- Thumbs: `Alt · SYM · Super · Space | Enter · Bksp · NUM · (empty)`. SYM (layer 1, left thumb) and NUM (layer 2, right thumb: numpad on the left hand, arrows/Home/End/PgUp/PgDn on the right) are hold layers (`MO`), so numbers are typed with the hand opposite the thumb holding the layer. Holding both opens FUN through the stock firmware's tri-layer, which turns layer 3 on only while 1 and 2 are both on, so a lone `MO(3)` never works (layer 3: F1–F12 on the left; volume, play, brightness and Print Screen on the right, Reset/bootloader on the top-right letter key for flashing). SYM + Bksp is Del. The inner keys (under the OLEDs) are Print Screen (left, flameshot in sway) and `=` (right). Top-left is `` ` ``, top-right is Del.
- Corne-ready: everything on SYM/NUM/FUN sits on the three letter rows and thumbs 2–4 (the keys a Corne has). Lily-only extras are the number row, outer thumbs, top corners and inner keys. Alt (outer left thumb) is the one base key with no Corne spot; it has gone unused since the sway mod moved to Super, and the 6x3 trial keeps it reachable as hold-Enter.
- Home-row left pinky is Ctrl on hold / Esc on tap; Shift is bottom-left.
- Firmware: `qmk/` is a QMK userspace with the `v2` keymap (same layers as the JSON, keep them in sync; plus portrait OLEDs: left = boxed WPM line graph (last 30 s, dotted guide every 50 wpm) + Luna, who jumps on Space, crouches on Ctrl and barks on Shift; right = layer, WPM and held modifiers in 2x text; FUN + Y (VIA `CUSTOM(0)`, `QK_KB_0`) switches the left OLED to a debug screen (`debug.c`): live map of every switch (dots if the right half is cut off), the last key's position, name, hex code and hold time, active layers and Auto Shift, off at power-up; key names cost ~2.1 KB of flash (`KEYCODE_STRING_ENABLE` in `rules.mk`); Auto Shift on numbers and symbols: hold one past 175 ms for its shifted character, sent once, tap-then-hold repeats). Build with `qmk compile -kb lily58/rev1 -km v2` (`qmk config user.overlay_dir=~/.dotfiles/qmk`). Flash each half with the USB cable in that half: run `just recipes qmk flash` (`qmk flash -kb lily58/rev1 -km v2`), then hold thumb 2 + the outer top corner key of that half (SYM + top-left = bootloader; the half with the cable acts as the left half, so on the right half it's thumb 2 + top-right).
- sway `$mod` is Super (`Mod4`), which leaves Alt free. Alt shortcuts (zsh `Alt+b/f/d`, LazyVim `Alt+j/k`) exist but go unused, so don't plan the layout around Alt.
- sway workspaces: Super + `a s d f g` / `q w e r t` = 1–10 (add Shift to move a window), the same keys as the tmux window bindings. Number keys are unbound in both, so it all works on a Corne. The defaults those letters displaced: launcher Super+p, fullscreen Super+m, kill Super+x, focus parent Super+u, split toggle Super+i, layout cycle Super+o, resize Super+z.
- tmux prefix is the default `C-b` (home-row Ctrl + B, both left hand); windows 1–10 on prefix + `a s d f g` / `q w e r t`.

`zmk-config/` is the ZMK firmware config for the wireless Corne 6x3 (nRF52840 controllers, built as `nice_nano_v2`), ported from `kbd/lily58/v2-6x3.json`; keep the two in sync:

- Pushing a change under `zmk-config/` builds it in GitHub Actions (`.github/workflows/zmk.yml`); download the `firmware` artifact. ZMK is pinned to v0.3 in both `west.yml` and the workflow. The folder must stay at the repo root and can't be called `zmk`, since the build clones ZMK there.
- Flash: double-tap reset on a half and copy its `.uf2` to the USB drive that appears. Keymap-only changes need just the left half, which runs the keymap. `settings_reset.uf2` on both halves clears pairings.
- Auto Shift is the `&as <held> <tapped>` hold-tap: 175 ms, shifted character sent once, tap-then-hold repeats. Unlike QMK it also acts while Ctrl/Super/Alt is held.
- FUN differs from the Lily: Y = USB/Bluetooth output, U I O = Bluetooth host 1-3, P = unpair the current host, and Tab is a second bootloader key (it acts on the half it is pressed on).

`kbd/km40/` is for the MMD KM40, a 40% board (4x12 matrix, 44 keys, USB `28E9:3199`) on its vendor firmware; nothing in `qmk/` targets it. `via-definition.json` tells VIA what the board is; `v1.json` is the layout ported from `v2-6x3.json`, and `km40.layout.json` is the stock-style one, kept as a backup:

- usevia.app has no built-in definition for the board, so load the definition once per browser profile before the layout: Settings → Show Design tab, then Design → Load Draft Definition with V2 definitions off. The `qmk_lighting` warning there is harmless (the board speaks VIA protocol 12).
- The definition is the [community fix](https://gist.github.com/coldi1337/6438b6a58805ad274b9d7cc939acf221) of the vendor file: left spacebar is matrix `3,5`, right is `3,6`. The vendor file puts both on `3,5`, so they can't be mapped separately.
- `v1.json` keeps BASE/SYM/NUM/FUN on layers 0–3 with the Lily58's letter rows. Bottom row: `Alt · Super · SYM · Space · FUN · NUM · ; · ' · Ctrl`, with FUN on the 1u middle key and NUM on the right spacebar, so SYM and NUM are both next to the thumbs. Bksp and Enter are on the right edge (top and home row), with right Shift below them; SYM + Bksp is Del. Super and SYM are swapped from the Lily so SYM is next to Space. `/` is left of Z (`?` is also SYM + `.`), `-` is SYM + O, `\` is SYM + X. FUN is its own `MO(3)` key, so it doesn't need the tri-layer or SYM + NUM. FUN is the stock config layer (BT1–3/2.4G on `a s d f`, battery, lighting, Win Lock, Reset on the left spacebar) plus F1–F12 across the top row and USB on the Ctrl/Esc key; no media keys. The layer keys stay `KC_TRNS` on FUN (stock has `` ` `` under NUM), so letting go can't leave FUN stuck. Modifiers for F-key combos go down before FUN, since FUN has config keys on Shift, Super, Alt and Ctrl. Layers 4–9 are the backup's, so Mac mode stays stock.
- In the backup, layers 0–4 are the Windows set and 5–9 the Mac set. Layer 0 is the bottom layer, so a transparent key (`KC_TRNS`) there does nothing. Keep Space on at least one spacebar.

## Zsh Config Split

The zsh config is split across three files that source each other in order:

- `.zsh_path` — all PATH management (sourced first from `.zshrc`)
- `.zshrc` — Oh My Zsh setup, exports, OS-specific aliases
- `.zsh_aliases` — all aliases (sourced last from `.zshrc`)

## Neovim Structure

Built on [LazyVim](https://lazyvim.github.io). Custom plugins live in `nvim/lua/plugins/`. Several AI plugins (`avante.lua`, `code-companion.lua`) are currently **disabled** with `if true then return {} end` at the top — remove that guard to enable them.

Formatters are configured in `nvim/lua/config/conform.lua`. LSP servers are managed via Mason (`nvim/lua/plugins/mason.lua`).

## Pre-commit Hooks

`gitleaks` runs on every commit to detect secrets. Install hooks before committing:

```
pip install pre-commit
pre-commit install
```

## Hardcoded Paths

Avoid absolute paths that embed usernames. Use `~` or `$HOME` instead. The only place this matters in practice is tmux-resurrect's `@resurrect-dir`.
