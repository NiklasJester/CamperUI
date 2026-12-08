#pragma once

// ============================================================================
// CamperUI Board Target Configuration
// Select via compiler flag:
//   -DBOARD_WAVESHARE_4   (Default: Waveshare ESP32-S3-Touch-LCD-4, 480x480)
//   -DBOARD_WAVESHARE_7   (Waveshare ESP32-S3-Touch-LCD-7, 800x480, CH422G)
// ============================================================================

#if !defined(BOARD_WAVESHARE_4) && !defined(BOARD_WAVESHARE_7)
#define BOARD_WAVESHARE_4 1
#endif

#if defined(BOARD_WAVESHARE_7)

#define BOARD_ID                    "7inch"
#define BOARD_DISPLAY_NAME          "Waveshare 7\" (800x480)"
#define BOARD_SCREEN_WIDTH          800
#define BOARD_SCREEN_HEIGHT         480
#define BOARD_IS_WIDESCREEN         1
#define BOARD_DEFAULT_ROTATION      0

// Features
#define BOARD_HAS_SPI_PANEL_INIT    0
#define BOARD_HAS_PWM_BACKLIGHT     0
#define BOARD_HAS_BATTERY_ADC       0
#define BOARD_HAS_BUZZER            0

// I2C & Touch (GT911 + CH422G)
#define BOARD_I2C_SDA               8
#define BOARD_I2C_SCL               9
#define BOARD_I2C_FREQ              400000UL
#define BOARD_TOUCH_INT             4
#define BOARD_TOUCH_SWAP_XY         0
#define BOARD_TOUCH_INVERT_X        0
#define BOARD_TOUCH_INVERT_Y        0

// RGB565 Parallel Panel (ST7262 / EK9716, 800x480)
#define BOARD_RGB_DE                5
#define BOARD_RGB_VSYNC             3
#define BOARD_RGB_HSYNC             46
#define BOARD_RGB_PCLK              7

#define BOARD_RGB_R0                1
#define BOARD_RGB_R1                2
#define BOARD_RGB_R2                42
#define BOARD_RGB_R3                41
#define BOARD_RGB_R4                40

#define BOARD_RGB_G0                39
#define BOARD_RGB_G1                0
#define BOARD_RGB_G2                45
#define BOARD_RGB_G3                48
#define BOARD_RGB_G4                47
#define BOARD_RGB_G5                21

#define BOARD_RGB_B0                14
#define BOARD_RGB_B1                38
#define BOARD_RGB_B2                18
#define BOARD_RGB_B3                17
#define BOARD_RGB_B4                10

#define BOARD_RGB_HSYNC_POLARITY    0
#define BOARD_RGB_HSYNC_FRONT_PORCH 8
#define BOARD_RGB_HSYNC_PULSE_WIDTH 4
#define BOARD_RGB_HSYNC_BACK_PORCH  8

#define BOARD_RGB_VSYNC_POLARITY    0
#define BOARD_RGB_VSYNC_FRONT_PORCH 8
#define BOARD_RGB_VSYNC_PULSE_WIDTH 4
#define BOARD_RGB_VSYNC_BACK_PORCH  8

#define BOARD_RGB_PCLK_ACTIVE_NEG   1
#define BOARD_RGB_PCLK_HZ           14000000L
// 10 lines * 800 px * 2 B * 2 bounce buffers = 32 KB internal SRAM (keeps plenty of SRAM for WiFi)
#define BOARD_RGB_BOUNCE_LINES      10
#define BOARD_LVGL_DRAW_LINES       16

#else // BOARD_WAVESHARE_4 (Default)

#define BOARD_ID                    "4inch"
#define BOARD_DISPLAY_NAME          "Waveshare 4\" (480x480)"
#define BOARD_SCREEN_WIDTH          480
#define BOARD_SCREEN_HEIGHT         480
#define BOARD_IS_WIDESCREEN         0
#define BOARD_DEFAULT_ROTATION      2

// Features
#define BOARD_HAS_SPI_PANEL_INIT    1
#define BOARD_HAS_PWM_BACKLIGHT     1
#define BOARD_HAS_BATTERY_ADC       1
#define BOARD_HAS_BUZZER            1

// I2C & Touch (GT911 + CH32V003)
#define BOARD_I2C_SDA               15
#define BOARD_I2C_SCL               7
#define BOARD_I2C_FREQ              400000UL
#define BOARD_TOUCH_INT             -1
#define BOARD_TOUCH_SWAP_XY         0
#define BOARD_TOUCH_INVERT_X        0
#define BOARD_TOUCH_INVERT_Y        0

// ST7701S 3-wire SWSPI init bus
#define BOARD_LCD_SPI_CS            42
#define BOARD_LCD_SPI_SCK           2
#define BOARD_LCD_SPI_MOSI          1

// RGB565 Parallel Panel (ST7701S, 480x480)
#define BOARD_RGB_DE                40
#define BOARD_RGB_VSYNC             39
#define BOARD_RGB_HSYNC             38
#define BOARD_RGB_PCLK              41

#define BOARD_RGB_R0                46
#define BOARD_RGB_R1                3
#define BOARD_RGB_R2                8
#define BOARD_RGB_R3                18
#define BOARD_RGB_R4                17

#define BOARD_RGB_G0                14
#define BOARD_RGB_G1                13
#define BOARD_RGB_G2                12
#define BOARD_RGB_G3                11
#define BOARD_RGB_G4                10
#define BOARD_RGB_G5                9

#define BOARD_RGB_B0                5
#define BOARD_RGB_B1                45
#define BOARD_RGB_B2                48
#define BOARD_RGB_B3                47
#define BOARD_RGB_B4                21

#define BOARD_RGB_HSYNC_POLARITY    1
#define BOARD_RGB_HSYNC_FRONT_PORCH 10
#define BOARD_RGB_HSYNC_PULSE_WIDTH 8
#define BOARD_RGB_HSYNC_BACK_PORCH  50

#define BOARD_RGB_VSYNC_POLARITY    1
#define BOARD_RGB_VSYNC_FRONT_PORCH 10
#define BOARD_RGB_VSYNC_PULSE_WIDTH 8
#define BOARD_RGB_VSYNC_BACK_PORCH  20

#define BOARD_RGB_PCLK_ACTIVE_NEG   0
#define BOARD_RGB_PCLK_HZ           12000000L
#define BOARD_RGB_BOUNCE_LINES      20
#define BOARD_LVGL_DRAW_LINES       20

#endif
