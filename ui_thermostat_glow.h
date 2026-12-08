#pragma once

#include <lvgl.h>
#include <esp_heap_caps.h>
#include <math.h>
#include "ui_main.h"

// Soft Home-Assistant-style radial glow using an 8-bit alpha mask (LV_IMG_CF_ALPHA_8BIT)
// stored once in PSRAM. Transparent pixels outside the glow leave the exact underlying
// theme background untouched (Dark Mode, Light Mode, or any Custom Theme).
class ThermostatGlow {
public:
    static constexpr int SIZE = 216;

    lv_obj_t *attach(lv_obj_t *parent, lv_obj_t *align_ref) {
        ensure_shared_mask();
        if (!s_mask) return nullptr;

        _img = lv_img_create(parent);
        lv_obj_remove_style_all(_img);
        lv_img_set_src(_img, &s_dsc);
        lv_obj_clear_flag(_img, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_img_recolor_opa(_img, LV_OPA_COVER, 0);
        lv_obj_align_to(_img, align_ref, LV_ALIGN_CENTER, 0, 0);
        lv_obj_move_background(_img);
        lv_obj_add_flag(_img, LV_OBJ_FLAG_HIDDEN);

        _valid = false;
        return _img;
    }

    void reset() {
        _img = nullptr;
        _valid = false;
    }

    // active=false hides the glow completely; peak_alpha is 0..255 (typical 100..125 in dark mode).
    void update(bool active, lv_color_t glow_color, uint8_t peak_alpha = 112) {
        if (!_img || !s_mask) return;

        if (!active) {
            if (!lv_obj_has_flag(_img, LV_OBJ_FLAG_HIDDEN)) {
                lv_obj_add_flag(_img, LV_OBJ_FLAG_HIDDEN);
            }
            return;
        }

        // Slightly softer in light mode so dark text stays sharp
        uint8_t effective_peak = state.dark_mode ? peak_alpha : (uint8_t)((peak_alpha * 65) / 100);

        if (!_valid || _last_color.full != glow_color.full || _last_peak != effective_peak) {
            lv_obj_set_style_img_recolor(_img, glow_color, 0);
            lv_obj_set_style_img_opa(_img, effective_peak, 0);
            _last_color = glow_color;
            _last_peak = effective_peak;
            _valid = true;
        }

        if (lv_obj_has_flag(_img, LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_clear_flag(_img, LV_OBJ_FLAG_HIDDEN);
        }
    }

private:
    static void ensure_shared_mask() {
        if (s_mask) return;
        size_t bytes = (size_t)SIZE * (size_t)SIZE;
        s_mask = (uint8_t *)heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!s_mask) {
            s_mask = (uint8_t *)malloc(bytes);
        }
        if (!s_mask) return;

        const float half = (SIZE - 1) * 0.5f;
        const float inv_r2 = 1.0f / (half * half);

        // 2x2 Bayer dither matrix to break up RGB565 quantization rings
        static const int8_t bayer[2][2] = {
            {-5,  2},
            { 5, -2}
        };

        for (int y = 0; y < SIZE; ++y) {
            float dy = (float)y - half;
            float dy2 = dy * dy;
            uint8_t *row = s_mask + y * SIZE;
            const int8_t *b_row = bayer[y & 1];

            for (int x = 0; x < SIZE; ++x) {
                float dx = (float)x - half;
                float norm_r2 = (dx * dx + dy2) * inv_r2;
                if (norm_r2 >= 1.0f) {
                    row[x] = 0;
                    continue;
                }

                // Smooth Gaussian glow tapering cleanly to exact 0 at circle boundary
                float edge = 1.0f - norm_r2;
                float g = expf(-2.5f * norm_r2) * edge * edge;
                int a = (int)(g * 255.0f + 0.5f);
                if (a <= 2) {
                    row[x] = 0;
                    continue;
                }

                // Apply subtle Bayer dither only where alpha is well above 0
                if (a >= 10 && a <= 248) {
                    a += b_row[x & 1];
                    if (a < 0) a = 0;
                    else if (a > 255) a = 255;
                }
                row[x] = (uint8_t)a;
            }
        }

        memset(&s_dsc, 0, sizeof(s_dsc));
        s_dsc.header.always_zero = 0;
        s_dsc.header.w = SIZE;
        s_dsc.header.h = SIZE;
        s_dsc.header.cf = LV_IMG_CF_ALPHA_8BIT;
        s_dsc.data_size = bytes;
        s_dsc.data = s_mask;
    }

    static inline uint8_t *s_mask = nullptr;
    static inline lv_img_dsc_t s_dsc = {};

    lv_obj_t *_img = nullptr;
    lv_color_t _last_color = {};
    uint8_t _last_peak = 0;
    bool _valid = false;
};
