#pragma once

#include <Arduino.h>
#include <Wire.h>

// Lightweight I2C driver for the CH422G IO Expander on Waveshare ESP32-S3-Touch-LCD-7.
// Note: CH422G uses dedicated 7-bit I2C command addresses (no register sub-address byte):
//   0x24 (WR_SET): System config (bit 0 = IO_OE: 1 enables EXIO0..EXIO7 push-pull outputs)
//   0x38 (WR_IO):  EXIO0..EXIO7 output states
namespace WS_CH422G_IO {
    static constexpr uint8_t ADDR_WR_SET = 0x24;
    static constexpr uint8_t ADDR_WR_IO  = 0x38;

    static constexpr uint8_t MODE_IO_OE  = 0x01; // Enable IO0..IO7 output mode

    static constexpr uint8_t EXIO1_TP_RST  = (1U << 1); // Touch controller reset (active low)
    static constexpr uint8_t EXIO2_LCD_BL  = (1U << 2); // LCD Backlight enable (active high)
    static constexpr uint8_t EXIO3_LCD_RST = (1U << 3); // LCD Reset (active low)
    static constexpr uint8_t EXIO4_SD_CS   = (1U << 4); // MicroSD CS (active low -> keep HIGH)
    static constexpr uint8_t EXIO5_USB_SEL = (1U << 5); // 0 = USB, 1 = CAN (keep 0 for USB!)

    // Idle state with everything enabled and USB active
    static constexpr uint8_t STATE_ACTIVE = EXIO1_TP_RST | EXIO2_LCD_BL | EXIO3_LCD_RST | EXIO4_SD_CS;
    // Backlight off while keeping Touch, LCD, SD_CS and USB stable
    static constexpr uint8_t STATE_BL_OFF = EXIO1_TP_RST | EXIO3_LCD_RST | EXIO4_SD_CS;

    bool begin(TwoWire &wire, int sda, int scl, uint32_t freq, int tp_int_pin, Print *log = nullptr);
    bool setBacklight(TwoWire &wire, bool on);
    bool pulseLcdReset(TwoWire &wire);
    uint8_t currentOutputs();
}
