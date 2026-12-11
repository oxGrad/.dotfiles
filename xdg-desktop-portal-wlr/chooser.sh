#!/bin/sh
# xdpw chooser: pick a monitor with wofi
# shortcut: monitors only; wlroots 0.19 (sway 1.11) lacks ext_foreign_toplevel_image_capture_source_manager_v1,
# so xdpw segfaults on a "Window:" pick. Restore the window list from a285639 once wlroots offers it.
list=$(swaymsg -t get_outputs | jq -r '.[] | select(.active) | "  \(.name)\tMonitor: \(.name)"')
pick=$(printf '%s\n' "$list" | cut -f1 | wofi --dmenu --prompt "Share") || exit 0
printf '%s\n' "$list" | awk -F'\t' -v p="$pick" '$1 == p { print $2; exit }'
