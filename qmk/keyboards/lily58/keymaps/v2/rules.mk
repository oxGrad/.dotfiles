VIA_ENABLE = yes
OLED_ENABLE = yes
WPM_ENABLE = yes
EXTRAKEY_ENABLE = yes    # volume, play, brightness on FUN
AUTO_SHIFT_ENABLE = yes  # numbers and symbols only, see config.h
KEYCODE_STRING_ENABLE = yes  # key names on the debug screen; remove for ~2.1 KB (names go blank)
MOUSEKEY_ENABLE = no     # unused; frees flash on the Pro Micro
LTO_ENABLE = yes         # link-time optimisation: smaller firmware
MAGIC_ENABLE = no
SPACE_CADET_ENABLE = no
GRAVE_ESC_ENABLE = no

SRC += luna.c
SRC += debug.c
