#include "WS_CH422G_IO.h"

namespace WS_CH422G_IO {
    static uint8_t s_outputs = STATE_ACTIVE;

    static uint8_t writeCommand(TwoWire &wire, uint8_t i2c_addr, uint8_t val) {
        wire.beginTransmission(i2c_addr);
        wire.write(val);
        return wire.endTransmission();
    }

    bool begin(TwoWire &wire, int sda, int scl, uint32_t freq, int tp_int_pin, Print *log) {
        wire.begin(sda, scl, freq);
        delay(10);

        // Enable IO0..IO7 outputs on CH422G (0x24 <- 0x01)
        uint8_t err_mode = writeCommand(wire, ADDR_WR_SET, MODE_IO_OE);
        if (log) {
            log->printf("[CH422G] WR_SET(0x%02X)=0x%02X -> err=%u\n", ADDR_WR_SET, MODE_IO_OE, err_mode);
        }

        // Hold GT911 INT LOW during reset so GT911 reliably latches I2C address 0x5D
        if (tp_int_pin >= 0) {
            pinMode(tp_int_pin, OUTPUT);
            digitalWrite(tp_int_pin, LOW);
            delay(5);
        }

        // Assert TP_RST=0, LCD_RST=0, LCD_BL=0, keep SD_CS=1 and USB_SEL=0
        uint8_t reset_state = EXIO4_SD_CS;
        uint8_t err_rst = writeCommand(wire, ADDR_WR_IO, reset_state);
        delay(25);

        // Release TP_RST=1, LCD_RST=1 and turn on LCD_BL=1
        s_outputs = STATE_ACTIVE;
        uint8_t err_act = writeCommand(wire, ADDR_WR_IO, s_outputs);
        delay(60);

        // Release GT911 INT back to floating input after address latching
        if (tp_int_pin >= 0) {
            pinMode(tp_int_pin, INPUT);
        }
        delay(60);

        if (log) {
            log->printf("[CH422G] WR_IO(0x%02X) reset=0x%02X(err=%u) active=0x%02X(err=%u)\n",
                        ADDR_WR_IO, reset_state, err_rst, s_outputs, err_act);
        }

        return (err_mode == 0 && err_rst == 0 && err_act == 0);
    }

    bool setBacklight(TwoWire &wire, bool on) {
        if (on) s_outputs |= EXIO2_LCD_BL;
        else    s_outputs &= (uint8_t)(~EXIO2_LCD_BL);
        // Always ensure USB_SEL stays 0 and SD_CS stays 1
        s_outputs = (uint8_t)((s_outputs | EXIO4_SD_CS) & ~EXIO5_USB_SEL);
        return writeCommand(wire, ADDR_WR_IO, s_outputs) == 0;
    }

    bool pulseLcdReset(TwoWire &wire) {
        // Pulse only LCD_RST low while keeping TP_RST high and USB_SEL=0
        uint8_t low_state = (uint8_t)((s_outputs & ~EXIO3_LCD_RST) | EXIO4_SD_CS) & ~EXIO5_USB_SEL;
        writeCommand(wire, ADDR_WR_IO, low_state);
        delay(20);
        s_outputs |= EXIO3_LCD_RST;
        bool ok = writeCommand(wire, ADDR_WR_IO, s_outputs) == 0;
        delay(80);
        return ok;
    }

    uint8_t currentOutputs() {
        return s_outputs;
    }
}
