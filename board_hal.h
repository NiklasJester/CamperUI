#pragma once

#include <Arduino.h>
#include "board_config.h"

// Unified Hardware Abstraction Layer for 4" (CH32V003 + ST7701S) and 7" (CH422G + RGB)
bool board_io_init(Print *log = nullptr);
void board_backlight_set_brightness(int brightness_pct);
void board_backlight_off();
void board_panel_hardware_reset();
