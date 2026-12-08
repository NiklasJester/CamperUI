#include "board_hal.h"
#include "ui_screensaver.h"
#include <Wire.h>

#if defined(BOARD_WAVESHARE_7)
#include "WS_CH422G_IO.h"
#else
#include "WS_CH32_IO.h"
#endif

extern TwoWire Wire;

bool board_io_init(Print *log) {
#if defined(BOARD_WAVESHARE_7)
    return WS_CH422G_IO::begin(Wire, BOARD_I2C_SDA, BOARD_I2C_SCL, BOARD_I2C_FREQ, BOARD_TOUCH_INT, log);
#else
    return WS_CH32_IO::begin(Wire, BOARD_I2C_SDA, BOARD_I2C_SCL, BOARD_I2C_FREQ, log);
#endif
}

void board_backlight_set_brightness(int brightness_pct) {
#if BOARD_HAS_PWM_BACKLIGHT
    uint8_t pwm = ui_screensaver_brightness_to_pwm(brightness_pct);
    WS_CH32_IO::setPwm(Wire, pwm);
#else
    // CH422G on 7" board supports digital ON/OFF only
    WS_CH422G_IO::setBacklight(Wire, brightness_pct > 0);
#endif
}

void board_backlight_off() {
#if BOARD_HAS_PWM_BACKLIGHT
    WS_CH32_IO::setPwm(Wire, 255); // 255 is OFF for inverted PWM on CH32V003
#else
    WS_CH422G_IO::setBacklight(Wire, false);
#endif
}

void board_panel_hardware_reset() {
#if defined(BOARD_WAVESHARE_7)
    // On 7" board, CH422G::begin() already performed the synchronized LCD+Touch reset;
    // pulse only LCD_RST here without touching TP_RST.
    WS_CH422G_IO::pulseLcdReset(Wire);
#else
    // ST7701S on Waveshare 4" needs physical RESX pulse via CH32V003 on soft reboots
    WS_CH32_IO::writeRegister(Wire, WS_CH32_IO::REG_OUTPUT,
                              WS_CH32_IO::PIN_SYS_EN | WS_CH32_IO::PIN_LCD_TOUCH_RST);
    delay(50);
    WS_CH32_IO::writeRegister(Wire, WS_CH32_IO::REG_OUTPUT,
                              WS_CH32_IO::OUT_DISPLAY_ON);
    delay(120);
#endif
}
