#include "ui_main.h"
#include "http_handler.h"
#include "buzzer.h"

static lv_obj_t *switches[16];
static lv_obj_t *lbl_switch_name[16];
static lv_obj_t *w_switches[8];
static lv_obj_t *lbl_wswitch_name[8];
static lv_obj_t *dimmers[10];
static lv_obj_t *lbl_dim_name[10];
static lv_obj_t *lbl_dim_pct[10];

// Dynamic dimmer bar color:
// At 0%: very low saturation (~12%), muted soft warm tone
// At 100%: vibrant, full-saturation incandescent orange (Hue 28 deg, Sat 100%, Val 100%)
static lv_color_t dimmer_color_for_val(int val) {
    int v = val;
    if (v < 0) v = 0;
    else if (v > 100) v = 100;
    lv_color_t target = ui_theme_dimmer();
    if (v >= 100) return target;
    if (v <= 0) return ui_theme_muted();
    return lv_color_mix(target, ui_theme_muted(), (uint8_t)(v * 255 / 100));
}

static void update_dimmer_visuals(int idx) {
    if (!dimmers[idx]) return;
    int val = state.dimmer_val[idx];
    
    lv_color_t color = dimmer_color_for_val(val);
    lv_obj_set_style_bg_color(dimmers[idx], color, LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_dir(dimmers[idx], LV_GRAD_DIR_NONE, LV_PART_INDICATOR);
    
    if (lbl_dim_pct[idx]) {
        if (val > 0) {
            lv_label_set_text_fmt(lbl_dim_pct[idx], "%d%%", val);
            lv_obj_set_style_text_color(lbl_dim_pct[idx], color, 0);
        } else {
            lv_label_set_text(lbl_dim_pct[idx], "Aus");
            lv_obj_set_style_text_color(lbl_dim_pct[idx], ui_theme_muted(), 0);
        }
    }
}

static int last_switch_state[16] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
static int last_wswitch_state[8] = {-1, -1, -1, -1, -1, -1, -1, -1};

static void apply_switch_tile_state(lv_obj_t *btn, lv_obj_t *lbl, bool on) {
    if (!btn) return;
    if (on) {
        ui_apply_soft_active_surface(btn, ui_theme_relay(), 0);
        if (lbl) ui_text_color_if_changed(lbl, ui_theme_text());
    } else {
        ui_apply_card_surface(btn, 0);
        lv_obj_set_style_border_color(btn, ui_theme_border(), 0);
        lv_obj_set_style_border_width(btn, ui_border_width(), 0);
        if (lbl) ui_text_color_if_changed(lbl, ui_theme_btn_text());
    }
}

static void update_switch_visual(int idx, bool force = false) {
    if (idx < 0 || idx >= 16 || !switches[idx]) return;
    bool on = state.switch_state[idx];
    if (!force && last_switch_state[idx] == (int)on) return;
    last_switch_state[idx] = (int)on;
    apply_switch_tile_state(switches[idx], lbl_switch_name[idx], on);
}

static void update_wswitch_visual(int idx, bool force = false) {
    if (idx < 0 || idx >= 8 || !w_switches[idx]) return;
    bool on = state.wrelay_state[idx];
    if (!force && last_wswitch_state[idx] == (int)on) return;
    last_wswitch_state[idx] = (int)on;
    apply_switch_tile_state(w_switches[idx], lbl_wswitch_name[idx], on);
}

static bool switches_animating = false;
static void switches_anim_cb(void *var, int32_t ratio);

static const uint32_t SWITCH_LOCK_HOLD_MS = 2000;
static uint32_t sw_press_start[16] = {0};
static bool sw_hold_triggered[16] = {false};
static uint32_t wr_press_start[8] = {0};
static bool wr_hold_triggered[8] = {false};

static void relay_btn_event_cb(lv_event_t * e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 16) return;
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED) {
        sw_press_start[idx] = millis();
        sw_hold_triggered[idx] = false;
    } else if (code == LV_EVENT_PRESSING) {
        if (sw_press_start[idx] != 0 && !sw_hold_triggered[idx]) {
            if (millis() - sw_press_start[idx] >= SWITCH_LOCK_HOLD_MS) {
                sw_hold_triggered[idx] = true;
                sw_press_start[idx] = 0;
                bool new_locked = !state.switch_locked[idx];
                state_set_switch_locked(idx, new_locked);
                buzzer_beep(40);
                ui_update_switches_tab();
            }
        }
    } else if (code == LV_EVENT_CLICKED) {
        if (sw_hold_triggered[idx]) {
            sw_hold_triggered[idx] = false;
            return;
        }
        if (state.switch_locked[idx]) {
            return; // Locked! Do not toggle
        }
        if (switches_animating) {
            lv_anim_del(NULL, switches_anim_cb);
            switches_animating = false;
        }
        http_publish_switch(idx, !state.switch_state[idx]);
        update_switch_visual(idx);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        sw_press_start[idx] = 0;
        if (code == LV_EVENT_PRESS_LOST) sw_hold_triggered[idx] = false;
    }
}

static void wrelay_btn_event_cb(lv_event_t * e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 8) return;
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED) {
        wr_press_start[idx] = millis();
        wr_hold_triggered[idx] = false;
    } else if (code == LV_EVENT_PRESSING) {
        if (wr_press_start[idx] != 0 && !wr_hold_triggered[idx]) {
            if (millis() - wr_press_start[idx] >= SWITCH_LOCK_HOLD_MS) {
                wr_hold_triggered[idx] = true;
                wr_press_start[idx] = 0;
                bool new_locked = !state.wrelay_locked[idx];
                state_set_wrelay_locked(idx, new_locked);
                buzzer_beep(40);
                ui_update_switches_tab();
            }
        }
    } else if (code == LV_EVENT_CLICKED) {
        if (wr_hold_triggered[idx]) {
            wr_hold_triggered[idx] = false;
            return;
        }
        if (state.wrelay_locked[idx]) {
            return; // Locked! Do not toggle
        }
        if (switches_animating) {
            lv_anim_del(NULL, switches_anim_cb);
            switches_animating = false;
        }
        http_publish_wrelay(idx, !state.wrelay_state[idx]);
        update_wswitch_visual(idx);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        wr_press_start[idx] = 0;
        if (code == LV_EVENT_PRESS_LOST) wr_hold_triggered[idx] = false;
    }
}

// ==========================================
// Dimmer Animation (Tab-Load Smooth Fill)
// ==========================================
static bool dimmer_animating[10] = {false};

static void dimmer_anim_cb(void *var, int32_t val) {
    int idx = (int)(intptr_t)var;
    if (idx < 0 || idx >= 10 || !dimmers[idx]) return;
    lv_slider_set_value(dimmers[idx], val, LV_ANIM_OFF);
    lv_color_t color = dimmer_color_for_val(val);
    lv_obj_set_style_bg_color(dimmers[idx], color, LV_PART_INDICATOR);
    if (lbl_dim_pct[idx]) {
        if (val > 0) {
            lv_label_set_text_fmt(lbl_dim_pct[idx], "%d%%", (int)val);
            lv_obj_set_style_text_color(lbl_dim_pct[idx], color, 0);
        } else {
            lv_label_set_text(lbl_dim_pct[idx], "Aus");
            lv_obj_set_style_text_color(lbl_dim_pct[idx], ui_theme_muted(), 0);
        }
    }
}

static void dimmer_anim_ready_cb(lv_anim_t *a) {
    int idx = (int)(intptr_t)a->var;
    if (idx >= 0 && idx < 10) {
        dimmer_animating[idx] = false;
        update_dimmer_visuals(idx);
    }
}

void ui_trigger_dimmers_anim() {
    int max_dim = state.dimmy_pro ? 10 : 8;
    for (int i = 0; i < max_dim; i++) {
        if (!dimmers[i]) continue;
        lv_anim_del((void*)(intptr_t)i, dimmer_anim_cb);
        if (state.dimmer_val[i] > 0) {
            dimmer_animating[i] = true;
            lv_slider_set_value(dimmers[i], 0, LV_ANIM_OFF);
            lv_color_t start_col = dimmer_color_for_val(0);
            lv_obj_set_style_bg_color(dimmers[i], start_col, LV_PART_INDICATOR);
            if (lbl_dim_pct[i]) {
                lv_label_set_text(lbl_dim_pct[i], "0%");
                lv_obj_set_style_text_color(lbl_dim_pct[i], start_col, 0);
            }
            lv_anim_t a;
            lv_anim_init(&a);
            lv_anim_set_var(&a, (void*)(intptr_t)i);
            lv_anim_set_exec_cb(&a, dimmer_anim_cb);
            lv_anim_set_time(&a, 600);
            lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
            lv_anim_set_values(&a, 0, state.dimmer_val[i]);
            lv_anim_set_ready_cb(&a, dimmer_anim_ready_cb);
            lv_anim_start(&a);
        } else {
            dimmer_animating[i] = false;
            lv_slider_set_value(dimmers[i], 0, LV_ANIM_OFF);
            update_dimmer_visuals(i);
        }
    }
}

// ==========================================
// Switches Animation (Tab-Load Color Fade)
// ==========================================
static void switches_anim_cb(void *var, int32_t ratio) {
    (void)var;
    uint8_t r = (uint8_t)(ratio > 255 ? 255 : (ratio < 0 ? 0 : ratio));
    lv_color_t bg_target = ui_theme_tinted_bg(ui_theme_relay(), 72, 46);
    lv_color_t border_target = ui_theme_relay();
    lv_color_t text_target = ui_theme_text();
    lv_color_t bg_start = ui_theme_card();
    lv_color_t border_start = ui_theme_border();
    lv_color_t text_start = ui_theme_btn_text();

    lv_color_t cur_bg = lv_color_mix(bg_target, bg_start, r);
    lv_color_t cur_border = lv_color_mix(border_target, border_start, r);
    lv_color_t cur_text = lv_color_mix(text_target, text_start, r);
    lv_coord_t bw = (r > 128 && ui_border_width() < 2) ? 2 : ui_border_width();

    for (int i = 0; i < 16; i++) {
        if (state.switch_visible[i] && switches[i] && state.switch_state[i]) {
            lv_obj_set_style_bg_color(switches[i], cur_bg, 0);
            lv_obj_set_style_border_color(switches[i], cur_border, 0);
            lv_obj_set_style_border_width(switches[i], bw, 0);
            if (lbl_switch_name[i]) {
                lv_obj_set_style_text_color(lbl_switch_name[i], cur_text, 0);
            }
        }
        if (i < 8 && state.show_wrelay && state.wrelay_visible[i] && w_switches[i] && state.wrelay_state[i]) {
            lv_obj_set_style_bg_color(w_switches[i], cur_bg, 0);
            lv_obj_set_style_border_color(w_switches[i], cur_border, 0);
            lv_obj_set_style_border_width(w_switches[i], bw, 0);
            if (lbl_wswitch_name[i]) {
                lv_obj_set_style_text_color(lbl_wswitch_name[i], cur_text, 0);
            }
        }
    }
}

static void switches_anim_ready_cb(lv_anim_t *a) {
    (void)a;
    switches_animating = false;
    for (int i = 0; i < 16; i++) {
        if (state.switch_visible[i] && switches[i]) update_switch_visual(i, true);
    }
    for (int i = 0; i < 8; i++) {
        if (state.show_wrelay && state.wrelay_visible[i] && w_switches[i]) update_wswitch_visual(i, true);
    }
}

void ui_trigger_switches_anim() {
    lv_anim_del(NULL, switches_anim_cb);
    bool has_active = false;
    for (int i = 0; i < 16; i++) {
        if (state.switch_visible[i] && switches[i] && state.switch_state[i]) has_active = true;
    }
    for (int i = 0; i < 8; i++) {
        if (state.show_wrelay && state.wrelay_visible[i] && w_switches[i] && state.wrelay_state[i]) has_active = true;
    }
    if (!has_active) {
        switches_animating = false;
        return;
    }

    switches_animating = true;
    for (int i = 0; i < 16; i++) {
        if (state.switch_visible[i] && switches[i] && state.switch_state[i]) {
            apply_switch_tile_state(switches[i], lbl_switch_name[i], false);
        }
    }
    for (int i = 0; i < 8; i++) {
        if (state.show_wrelay && state.wrelay_visible[i] && w_switches[i] && state.wrelay_state[i]) {
            apply_switch_tile_state(w_switches[i], lbl_wswitch_name[i], false);
        }
    }

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, NULL);
    lv_anim_set_exec_cb(&a, switches_anim_cb);
    lv_anim_set_time(&a, 500);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_values(&a, 0, 255);
    lv_anim_set_ready_cb(&a, switches_anim_ready_cb);
    lv_anim_start(&a);
}

static uint32_t dimmer_last_live_pub[10] = {0};
static int dimmer_last_pub_val[10] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
static int dimmer_press_start_val[10] = {0};
static uint32_t dimmer_press_time[10] = {0};
static bool dimmer_press_published[10] = {false};

static void dimmer_slider_event_cb(lv_event_t * e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 10) return;
    lv_obj_t *slider = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    
    if (code == LV_EVENT_PRESSED) {
        if (dimmer_animating[idx]) {
            lv_anim_del((void*)(intptr_t)idx, dimmer_anim_cb);
            dimmer_animating[idx] = false;
        }
        dimmer_press_start_val[idx] = state.dimmer_val[idx];
        dimmer_press_time[idx] = millis();
        dimmer_press_published[idx] = false;
        state.dimmer_hold_until[idx] = dimmer_press_time[idx] + 3000;
    } else if (code == LV_EVENT_PRESSING) {
        if (dimmer_animating[idx]) {
            lv_anim_del((void*)(intptr_t)idx, dimmer_anim_cb);
            dimmer_animating[idx] = false;
        }
        state.dimmer_hold_until[idx] = millis() + 3000;
    } else if (code == LV_EVENT_VALUE_CHANGED) {
        if (dimmer_animating[idx]) {
            lv_anim_del((void*)(intptr_t)idx, dimmer_anim_cb);
            dimmer_animating[idx] = false;
        }
        uint32_t now = millis();
        state.dimmer_hold_until[idx] = now + 3000;
        int val = lv_slider_get_value(slider);
        state.dimmer_val[idx] = val;
        update_dimmer_visuals(idx);
        // Delay live publish briefly so starting a vertical scroll on a slider does not fire a bogus request
        if (now - dimmer_press_time[idx] >= 120 &&
            now - dimmer_last_live_pub[idx] >= 180 &&
            abs(val - dimmer_last_pub_val[idx]) >= 3) {
            dimmer_last_live_pub[idx] = now;
            dimmer_last_pub_val[idx] = val;
            dimmer_press_published[idx] = true;
            http_publish_dimmer(idx, val);
        }
    } else if (code == LV_EVENT_PRESS_LOST) {
        // Vertical scroll took over before user committed a horizontal drag -> revert to original value
        if (!dimmer_press_published[idx]) {
            state.dimmer_val[idx] = dimmer_press_start_val[idx];
            lv_slider_set_value(slider, dimmer_press_start_val[idx], LV_ANIM_OFF);
            update_dimmer_visuals(idx);
            state.dimmer_hold_until[idx] = 0;
        } else {
            int val = state.dimmer_val[idx];
            if (dimmer_last_pub_val[idx] != val) {
                dimmer_last_pub_val[idx] = val;
                dimmer_last_live_pub[idx] = millis();
                http_publish_dimmer(idx, val);
            }
            state.dimmer_hold_until[idx] = millis() + 2000;
        }
    } else if (code == LV_EVENT_RELEASED) {
        int val = state.dimmer_val[idx];
        if (dimmer_last_pub_val[idx] != val || val != dimmer_press_start_val[idx]) {
            dimmer_last_pub_val[idx] = val;
            dimmer_last_live_pub[idx] = millis();
            http_publish_dimmer(idx, val);
        }
        // Give VanPi time to apply the new value before polling overrides it again
        state.dimmer_hold_until[idx] = millis() + 2000;
    }
}

void ui_update_switches_tab() {
    for (int i = 0; i < 16; i++) {
        if (state.switch_visible[i] && switches[i]) {
            if (!switches_animating) update_switch_visual(i);
            if (lbl_switch_name[i]) {
                char buf[96];
                if (state.switch_locked[i]) {
                    snprintf(buf, sizeof(buf), MDI_LOCK " %s", state.switch_names[i].c_str());
                } else {
                    snprintf(buf, sizeof(buf), "%s", state.switch_names[i].c_str());
                }
                ui_label_set_text_if_changed(lbl_switch_name[i], buf);
            }
        }
    }
    for (int i = 0; i < 8; i++) {
        if (state.show_wrelay && state.wrelay_visible[i] && w_switches[i]) {
            if (!switches_animating) update_wswitch_visual(i);
            if (lbl_wswitch_name[i]) {
                char wlabel[96];
                if (state.wrelay_locked[i]) {
                    snprintf(wlabel, sizeof(wlabel), MDI_LOCK " " LV_SYMBOL_WIFI " %s", state.wrelay_names[i].c_str());
                } else {
                    snprintf(wlabel, sizeof(wlabel), LV_SYMBOL_WIFI " %s", state.wrelay_names[i].c_str());
                }
                ui_label_set_text_if_changed(lbl_wswitch_name[i], wlabel);
            }
        }
    }
}

void ui_update_dimmers_tab() {
    int max_dim = state.dimmy_pro ? 10 : 8;
    for (int i = 0; i < max_dim; i++) {
        if (dimmers[i]) {
            // Never move a slider under the user's finger or during entry animation
            if (lv_obj_has_state(dimmers[i], LV_STATE_PRESSED)) continue;
            if (dimmer_animating[i]) continue;
            if (lv_slider_get_value(dimmers[i]) != state.dimmer_val[i]) {
                lv_slider_set_value(dimmers[i], state.dimmer_val[i], LV_ANIM_OFF);
                update_dimmer_visuals(i);
            }
            if (lbl_dim_name[i]) {
                ui_label_set_text_if_changed(lbl_dim_name[i], state.dimmer_names[i].c_str());
            }
        }
    }
}

void ui_switches_reset() {
    for (int i = 0; i < 16; i++) {
        switches[i] = nullptr;
        lbl_switch_name[i] = nullptr;
        last_switch_state[i] = -1;
        sw_press_start[i] = 0;
        sw_hold_triggered[i] = false;
    }
    for (int i = 0; i < 8; i++) {
        w_switches[i] = nullptr;
        lbl_wswitch_name[i] = nullptr;
        last_wswitch_state[i] = -1;
        wr_press_start[i] = 0;
        wr_hold_triggered[i] = false;
    }
    for (int i = 0; i < 10; i++) {
        dimmers[i] = nullptr;
        lbl_dim_name[i] = nullptr;
        lbl_dim_pct[i] = nullptr;
        dimmer_last_live_pub[i] = 0;
        dimmer_last_pub_val[i] = -1;
        dimmer_press_start_val[i] = 0;
        dimmer_press_time[i] = 0;
        dimmer_press_published[i] = false;
    }
}

void ui_build_switches(lv_obj_t *parent) {
    for (int i = 0; i < 16; i++) {
        last_switch_state[i] = -1;
        sw_press_start[i] = 0;
        sw_hold_triggered[i] = false;
    }
    for (int i = 0; i < 8; i++) {
        last_wswitch_state[i] = -1;
        wr_press_start[i] = 0;
        wr_hold_triggered[i] = false;
    }

    ui_setup_tab_page(parent);

    // Relays Container: 440px (2 cols) on 4", 760px (4 cols) on 7"
    const lv_coord_t cw = UiLayout::content_width;
    const lv_coord_t col_gap = UiLayout::is_widescreen ? 12 : 16;
    const lv_coord_t btn_w = UiLayout::is_widescreen ? (cw - 3 * col_gap) / 4 : 212;
    const lv_coord_t lbl_w = btn_w - 16;

    lv_obj_t *cont_sw = lv_obj_create(parent);
    lv_obj_set_width(cont_sw, cw);
    lv_obj_set_height(cont_sw, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(cont_sw, 0, 0);
    lv_obj_set_style_border_width(cont_sw, 0, 0);
    lv_obj_set_flex_flow(cont_sw, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(cont_sw, 0, 0);
    lv_obj_set_style_pad_row(cont_sw, 10, 0);
    lv_obj_set_style_pad_column(cont_sw, col_gap, 0);
    lv_obj_set_style_flex_main_place(cont_sw, LV_FLEX_ALIGN_CENTER, 0);
    lv_obj_clear_flag(cont_sw, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(cont_sw, LV_ALIGN_TOP_MID, 0, 0);

    int max_relays = state.show_relay_ext ? 16 : 8;
    for (int i = 0; i < 16; i++) {
        switches[i] = NULL;
        lbl_switch_name[i] = NULL;
        if (i >= max_relays || !state.switch_visible[i]) continue;

        switches[i] = lv_btn_create(cont_sw);
        lv_obj_set_size(switches[i], btn_w, 82);
        lv_obj_set_style_radius(switches[i], ui_radius_card(), 0);
        lv_obj_set_style_border_width(switches[i], ui_border_width(), 0);
        lv_obj_set_style_shadow_width(switches[i], 0, 0);
        lv_obj_clear_flag(switches[i], LV_OBJ_FLAG_SCROLL_ON_FOCUS);
        lv_obj_add_event_cb(switches[i], relay_btn_event_cb, LV_EVENT_ALL, (void*)(intptr_t)i);

        lbl_switch_name[i] = lv_label_create(switches[i]);
        lv_obj_clear_flag(lbl_switch_name[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(lbl_switch_name[i], LV_OBJ_FLAG_EVENT_BUBBLE);
        char sname[96];
        if (state.switch_locked[i]) {
            snprintf(sname, sizeof(sname), MDI_LOCK " %s", state.switch_names[i].c_str());
        } else {
            snprintf(sname, sizeof(sname), "%s", state.switch_names[i].c_str());
        }
        lv_label_set_text(lbl_switch_name[i], sname);
        lv_label_set_long_mode(lbl_switch_name[i], LV_LABEL_LONG_WRAP);
        lv_obj_set_width(lbl_switch_name[i], lbl_w);
        lv_obj_set_style_text_font(lbl_switch_name[i], &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_align(lbl_switch_name[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(lbl_switch_name[i]);

        update_switch_visual(i, true);
    }

    // WiFi Relays
    for (int i = 0; i < 8; i++) {
        w_switches[i] = NULL;
        lbl_wswitch_name[i] = NULL;
        if (!state.show_wrelay || !state.wrelay_visible[i]) continue;

        w_switches[i] = lv_btn_create(cont_sw);
        lv_obj_set_size(w_switches[i], btn_w, 82);
        lv_obj_set_style_radius(w_switches[i], ui_radius_card(), 0);
        lv_obj_set_style_border_width(w_switches[i], ui_border_width(), 0);
        lv_obj_set_style_shadow_width(w_switches[i], 0, 0);
        lv_obj_clear_flag(w_switches[i], LV_OBJ_FLAG_SCROLL_ON_FOCUS);
        lv_obj_add_event_cb(w_switches[i], wrelay_btn_event_cb, LV_EVENT_ALL, (void*)(intptr_t)i);

        lbl_wswitch_name[i] = lv_label_create(w_switches[i]);
        lv_obj_clear_flag(lbl_wswitch_name[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(lbl_wswitch_name[i], LV_OBJ_FLAG_EVENT_BUBBLE);
        char wlabel[96];
        if (state.wrelay_locked[i]) {
            snprintf(wlabel, sizeof(wlabel), MDI_LOCK " " LV_SYMBOL_WIFI " %s", state.wrelay_names[i].c_str());
        } else {
            snprintf(wlabel, sizeof(wlabel), LV_SYMBOL_WIFI " %s", state.wrelay_names[i].c_str());
        }
        lv_label_set_text(lbl_wswitch_name[i], wlabel);
        lv_label_set_long_mode(lbl_wswitch_name[i], LV_LABEL_LONG_WRAP);
        lv_obj_set_width(lbl_wswitch_name[i], lbl_w);
        lv_obj_set_style_text_font(lbl_wswitch_name[i], &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_align(lbl_wswitch_name[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(lbl_wswitch_name[i]);

        update_wswitch_visual(i);
    }
}

void ui_build_dimmers(lv_obj_t *parent) {
    ui_setup_tab_page(parent);
    if (UiLayout::is_widescreen) {
        // 2-column grid on 7" (800x480): 2 * 374 + 12 = 760px -> up to 10 dimmers fit without scrolling!
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_style_pad_row(parent, 10, 0);
        lv_obj_set_style_pad_column(parent, 12, 0);
    } else {
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(parent, 7, 0);
    }

    const lv_coord_t card_w   = UiLayout::is_widescreen ? 374 : 440;
    const lv_coord_t card_h   = UiLayout::is_widescreen ? 62 : 54;
    const lv_coord_t pad_h    = UiLayout::is_widescreen ? 12 : 14;
    const lv_coord_t name_w   = UiLayout::is_widescreen ? 106 : 132;
    const lv_coord_t slider_x = UiLayout::is_widescreen ? 112 : 138;
    const lv_coord_t slider_w = UiLayout::is_widescreen ? 186 : 222;
    const lv_coord_t pct_w    = UiLayout::is_widescreen ? 44 : 46;

    int max_dim = state.dimmy_pro ? 10 : 8;
    for (int i = 0; i < 10; i++) {
        dimmers[i] = NULL;
        lbl_dim_name[i] = NULL;
        lbl_dim_pct[i] = NULL;
        if (i >= max_dim || !state.dimmer_visible[i]) continue;

        lv_obj_t *dim_card = ui_create_card(parent, card_w, card_h);
        lv_obj_set_style_pad_hor(dim_card, pad_h, 0);
        lv_obj_set_style_pad_ver(dim_card, 0, 0);
        
        // 1. Name label (Left side, vertically centered)
        lbl_dim_name[i] = lv_label_create(dim_card);
        lv_label_set_text(lbl_dim_name[i], state.dimmer_names[i].c_str());
        lv_obj_set_style_text_font(lbl_dim_name[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(lbl_dim_name[i], ui_theme_text(), 0);
        lv_label_set_long_mode(lbl_dim_name[i], LV_LABEL_LONG_DOT);
        lv_obj_set_width(lbl_dim_name[i], name_w);
        lv_obj_align(lbl_dim_name[i], LV_ALIGN_LEFT_MID, 0, 0);
        
        // 2. Modern Bar Slider (Middle, 26px thick, no knob/ball, fills like a level bar)
        dimmers[i] = lv_slider_create(dim_card);
        lv_obj_set_size(dimmers[i], slider_w, 26);
        lv_slider_set_range(dimmers[i], 0, 100);
        lv_slider_set_value(dimmers[i], state.dimmer_val[i], LV_ANIM_OFF);
        lv_obj_align(dimmers[i], LV_ALIGN_LEFT_MID, slider_x, 0);
        lv_obj_clear_flag(dimmers[i], LV_OBJ_FLAG_SCROLL_ON_FOCUS);
        // Allow vertical scroll gestures starting on a dimmer to chain to the parent page,
        // while keeping horizontal drags locked to the slider itself.
        lv_obj_add_flag(dimmers[i], LV_OBJ_FLAG_SCROLL_CHAIN_VER);
        lv_obj_add_flag(dim_card, LV_OBJ_FLAG_SCROLL_CHAIN_VER);
        
        // Track styling (capsule pill shape)
        lv_obj_set_style_bg_color(dimmers[i], ui_theme_track(), LV_PART_MAIN);
        lv_obj_set_style_radius(dimmers[i], ui_radius_button(), LV_PART_MAIN);
        lv_obj_set_style_border_width(dimmers[i], ui_border_width(), LV_PART_MAIN);
        lv_obj_set_style_border_color(dimmers[i], ui_theme_border(), LV_PART_MAIN);
        lv_obj_set_style_clip_corner(dimmers[i], true, LV_PART_MAIN);
        
        // Indicator styling
        lv_obj_set_style_radius(dimmers[i], ui_radius_button(), LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(dimmers[i], dimmer_color_for_val(state.dimmer_val[i]), LV_PART_INDICATOR);
        
        // Completely remove knob (no ball at the start or anywhere)
        lv_obj_remove_style(dimmers[i], NULL, (lv_style_selector_t)LV_PART_KNOB | (lv_style_selector_t)LV_STATE_ANY);
        lv_obj_set_style_bg_opa(dimmers[i], LV_OPA_TRANSP, LV_PART_KNOB);
        lv_obj_set_style_pad_all(dimmers[i], 0, LV_PART_KNOB);
        lv_obj_set_style_border_width(dimmers[i], 0, LV_PART_KNOB);
        lv_obj_set_style_shadow_width(dimmers[i], 0, LV_PART_KNOB);
        lv_obj_set_style_outline_width(dimmers[i], 0, LV_PART_KNOB);

        // Extended click area for easy fingertip touch interaction
        lv_obj_set_ext_click_area(dimmers[i], 10);

        lv_obj_add_event_cb(dimmers[i], dimmer_slider_event_cb, LV_EVENT_ALL, (void*)(intptr_t)i);

        // 3. Percentage / State label (Right side, vertically centered)
        lbl_dim_pct[i] = lv_label_create(dim_card);
        lv_label_set_text_fmt(lbl_dim_pct[i], "%d%%", state.dimmer_val[i]);
        lv_obj_set_style_text_font(lbl_dim_pct[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_align(lbl_dim_pct[i], LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_width(lbl_dim_pct[i], pct_w);
        lv_obj_align(lbl_dim_pct[i], LV_ALIGN_RIGHT_MID, 0, 0);

        update_dimmer_visuals(i);
    }
}
