// Settings Page
// Configure: default boot page, vehicle, UI theme and screen brightness.
// Theme selection is saved and applied on reboot (esp_restart).
// Swipe down (LV_DIR_BOTTOM) opens the multi-gauge page (see ui_event_settings_background).

#include "../ui.h"
#include <string.h>
#include "bsp_obd_dsp/nvs_storage.h"
#include "bsp_obd_dsp/lcd_driver/ST77916.h"
#include "app_obd_dsp/vehicle_profiles.h"
#include "app_obd_dsp/boot_media_mount.h"
#include "../ui_i18n.h"
#include "esp_system.h"

// Page names for the boot-page roller. Order must match the default-page
// switch in ui.c. (Brake temp moved into the CHART page.)
// 0=TEMP 1=INFO 2=CHART 3=NEEDLE 4=GEAR 5=RPM 6=SPEED
//
// NOTE: these stay English/ASCII on purpose. They are short technical page IDs
// that match the on-screen page titles' abbreviations, and the roller is only
// 140 px wide -- Chinese page names would overflow it.
static const char *page_names = "TEMP\nINFO\nCHART\nNEEDLE\nGEAR\nRPM\nSPEED";
#define BOOT_PAGE_COUNT 7


// Local references for settings widgets
static lv_obj_t *s_roller_page = NULL;
static lv_obj_t *s_roller_vehicle = NULL;
static lv_obj_t *s_roller_theme = NULL;
static lv_obj_t *s_roller_lang = NULL;
static lv_obj_t *s_slider_bright = NULL;
static lv_obj_t *s_label_bright_val = NULL;
static lv_obj_t *s_btn_rc = NULL;
static lv_obj_t *s_label_rc = NULL;
static bool s_rc_enabled = false;

// Callbacks
static void on_page_roller_change(lv_event_t *e)
{
    nvs_user_cfg_t cfg = *nvs_cfg_get();
    cfg.default_page = lv_roller_get_selected(s_roller_page);
    nvs_cfg_set(&cfg);
}

static void on_bright_slider_change(lv_event_t *e)
{
    int32_t val = lv_slider_get_value(s_slider_bright);
    if(val < 10) val = 10;
    lv_label_set_text_fmt(s_label_bright_val, "%ld%%", val);
    nvs_user_cfg_t cfg = *nvs_cfg_get();
    cfg.brightness_day = (uint8_t)val;
    nvs_cfg_set(&cfg);
    Set_Backlight((uint8_t)val);
}

static void on_rc_toggle(lv_event_t *e)
{
    (void)e;
    s_rc_enabled = !s_rc_enabled;
    lv_label_set_text(s_label_rc, s_rc_enabled ? "ON" : "OFF");   // fixed English on purpose
    lv_obj_set_style_text_color(s_label_rc,
        s_rc_enabled ? lv_color_hex(0x00CC66) : lv_color_hex(0x888888),
        LV_PART_MAIN);
    nvs_user_cfg_t cfg = *nvs_cfg_get();
    cfg.rc_enabled = s_rc_enabled ? 1 : 0;
    nvs_cfg_set(&cfg);
}

// Language change: persist, then reboot so every screen re-texts.
// Same reasoning as the theme roller below -- screens are built once at boot,
// so a restart is the simplest reliable way to re-label all of them.
static void on_lang_roller_change(lv_event_t *e)
{
    uint8_t selected = (uint8_t)lv_roller_get_selected(s_roller_lang);
    ui_i18n_set((ui_lang_t)selected);
    esp_restart();
}

// Multi-gauge entry: a plain click instead of a swipe gesture.
// Swiping down used to open the page, but a swipe now scrolls this list, and
// LVGL gives the scroll gesture priority -- so the gesture no longer reaches the
// page handler. A tappable row removes the ambiguity entirely.
static void on_multigauge_click(lv_event_t *e)
{
    (void)e;
    _ui_screen_change(&ui_ScreenPageMultiGauge, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0,
                      &ui_ScreenPageMultiGauge_screen_init);
}

static void on_vehicle_roller_change(lv_event_t *e)
{
    uint8_t selected = (uint8_t)lv_roller_get_selected(s_roller_vehicle);
    // vehicle_profile_set_active clamps out-of-range indices, no need here.
    nvs_user_cfg_t cfg = *nvs_cfg_get();
    cfg.vehicle_profile_idx = selected;
    nvs_cfg_set(&cfg);
    // Apply immediately so gear detection etc. picks it up without reboot.
    vehicle_profile_set_active(selected);
}

// Theme change: persist the selection, then reboot so every screen rebuilds
// with the new theme colors (screens are created once at boot).
static void on_theme_roller_change(lv_event_t *e)
{
    uint8_t selected = (uint8_t)lv_roller_get_selected(s_roller_theme);
    ui_theme_set_active(selected);   // writes theme_cfg.theme to NVS
    esp_restart();
}

// ---------------------------------------------------------------------------
//  Restore factory boot animation
//
//  A destructive action, so it is a plain tap on a normal row followed by an
//  explicit confirmation dialog. Long-press was considered and rejected: this
//  page is a scroll list (the gesture would fight scrolling) and a long-press
//  has no visible affordance on a touchscreen with no hover.
//
//  The dialog is a full-screen FLOATING overlay parented to the page's screen,
//  so it stays fixed over the scrolling rows, bezel ring and black ear image.
//  Tapping the dimmed backdrop cancels.
// ---------------------------------------------------------------------------
static lv_obj_t *s_restore_overlay = NULL;
static lv_obj_t *s_restore_msg = NULL;
static lv_obj_t *s_restore_cancel_btn = NULL;
static lv_obj_t *s_restore_confirm_btn = NULL;

static void restore_dialog_close(void)
{
    if (s_restore_overlay) {
        lv_obj_del(s_restore_overlay);
        s_restore_overlay = NULL;
        s_restore_msg = NULL;
        s_restore_cancel_btn = NULL;
        s_restore_confirm_btn = NULL;
    }
}

static void on_restore_overlay_click(lv_event_t *e)
{
    // Clicks on the dialog panel/buttons do not bubble, so any click arriving
    // here is a tap on the dimmed backdrop: treat it as "cancel".
    (void)e;
    restore_dialog_close();
}

static void on_restore_cancel(lv_event_t *e)
{
    (void)e;
    restore_dialog_close();
}

static void on_restore_confirm(lv_event_t *e)
{
    (void)e;
    if (!s_restore_overlay) return;

    // Hide both buttons first: a second tap must not start a second erase.
    lv_obj_add_flag(s_restore_cancel_btn, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_restore_confirm_btn, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_restore_msg, ui_i18n(STR_RESTORE_BUSY));
    lv_obj_set_style_text_color(s_restore_msg, ui_theme_color_lv(UI_COLOR_TEXT_PRIMARY), LV_PART_MAIN);
    lv_refr_now(NULL);   // paint the "restoring" state before the blocking flash work

    bool ok = boot_media_restore_factory();
    if (ok) {
        esp_restart();   // does not return; the factory animation plays from boot
    }

    // Failure: the dialog stays open so the user can retry or cancel.
    lv_label_set_text(s_restore_msg, ui_i18n(STR_RESTORE_FAILED));
    lv_obj_set_style_text_color(s_restore_msg, lv_color_hex(0xFF6B6B), LV_PART_MAIN);
    lv_obj_clear_flag(s_restore_cancel_btn, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_restore_confirm_btn, LV_OBJ_FLAG_HIDDEN);
}

// White pill = primary action (same look as the MULTI-GAUGE row);
// dark outlined pill = cancel, matching the dark roller palette.
static lv_obj_t *restore_dialog_button(lv_obj_t *parent, const char *text,
                                        int x, bool primary, lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 112, 36);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, x, -18);
    lv_obj_set_style_radius(btn, 18, LV_PART_MAIN);
    lv_obj_set_style_pad_all(btn, 0, LV_PART_MAIN);
    if (primary) {
        lv_obj_set_style_bg_color(btn, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(btn, 255, LV_PART_MAIN);
        lv_obj_set_style_border_width(btn, 0, LV_PART_MAIN);
    } else {
        lv_obj_set_style_bg_opa(btn, 0, LV_PART_MAIN);
        lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
        lv_obj_set_style_border_color(btn, lv_color_hex(0x888888), LV_PART_MAIN);
    }
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_EVENT_BUBBLE);   // don't reach the backdrop handler
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, I18N_FONT(&ui_font_FontTypoderSize20), LV_PART_MAIN);
    lv_obj_set_style_text_color(lbl, primary ? lv_color_hex(0x000000) : lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_center(lbl);
    return btn;
}

static void on_restore_click(lv_event_t *e)
{
    (void)e;
    if (s_restore_overlay) return;   // already open

    // Dimmed full-screen backdrop (blocks the page's scroll/gestures below).
    s_restore_overlay = lv_obj_create(lv_obj_get_screen(ui_ScreenPageSettings));
    lv_obj_add_flag(s_restore_overlay, LV_OBJ_FLAG_FLOATING);
    lv_obj_set_size(s_restore_overlay, 360, 360);
    lv_obj_set_pos(s_restore_overlay, 0, 0);
    lv_obj_set_style_bg_color(s_restore_overlay, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_restore_overlay, 170, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_restore_overlay, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(s_restore_overlay, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_restore_overlay, 0, LV_PART_MAIN);
    lv_obj_clear_flag(s_restore_overlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_restore_overlay, on_restore_overlay_click, LV_EVENT_CLICKED, NULL);

    lv_obj_t *panel = lv_obj_create(s_restore_overlay);
    lv_obj_set_size(panel, 300, 206);
    lv_obj_center(panel);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0x222222), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(panel, 255, LV_PART_MAIN);
    lv_obj_set_style_border_width(panel, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(panel, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_set_style_radius(panel, 16, LV_PART_MAIN);
    lv_obj_set_style_pad_all(panel, 0, LV_PART_MAIN);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_EVENT_BUBBLE);   // clicks inside must not close the dialog

    // Body text only (no separate title label) — this is the layout that was
    // verified on the real device.
    s_restore_msg = lv_label_create(panel);
    lv_label_set_text(s_restore_msg, ui_i18n(STR_RESTORE_MSG));
    lv_obj_set_style_text_font(s_restore_msg, I18N_FONT(&ui_font_FontTypoderSize16), LV_PART_MAIN);
    lv_obj_set_style_text_color(s_restore_msg, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
    lv_label_set_long_mode(s_restore_msg, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_restore_msg, 264);
    lv_obj_set_style_text_align(s_restore_msg, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(s_restore_msg, LV_ALIGN_TOP_MID, 0, 30);

    s_restore_cancel_btn = restore_dialog_button(panel, ui_i18n(STR_RESTORE_CANCEL),
                                                 -62, false, on_restore_cancel);
    s_restore_confirm_btn = restore_dialog_button(panel, ui_i18n(STR_RESTORE_CONFIRM),
                                                  62, true, on_restore_confirm);
}

void ui_ScreenPageSettings_screen_init(void)
{
    const nvs_user_cfg_t *cfg = nvs_cfg_get();

    ui_ScreenPageSettings = lv_obj_create(NULL);
    // Scrollable PAGE -- the same approach every other page in this project uses,
    // and the one that is known to respond to swipes on this hardware.
    // An earlier revision wrapped the rows in a nested scroller; that never
    // worked reliably (lv_obj_remove_style_all() on the container silently drops
    // the SCROLLABLE flag), so the extra layer has been removed entirely.
    // The bezel ring is marked FLOATING below so it stays put while the rows move.
    lv_obj_add_flag(ui_ScreenPageSettings, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(ui_ScreenPageSettings, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(ui_ScreenPageSettings, LV_SCROLLBAR_MODE_OFF);  // a bar would clip on the bezel
    lv_obj_set_style_radius(ui_ScreenPageSettings, 360, LV_PART_MAIN);
    ui_helpers_style_screen_bg(ui_ScreenPageSettings);
    lv_obj_set_style_bg_opa(ui_ScreenPageSettings, 255, LV_PART_MAIN);
    lv_obj_set_style_pad_all(ui_ScreenPageSettings, 0, LV_PART_MAIN);

    // Bezel ring (color from the active theme).
    // FLOATING detaches it from the scrollable content so the white circle is
    // drawn at a fixed screen position and does not travel up and down.
    lv_obj_t *ring = ui_helpers_create_ring(ui_ScreenPageSettings, 10);
    lv_obj_add_flag(ring, LV_OBJ_FLAG_FLOATING);

    // Black ear image at top (created before the widgets so the title and
    // rows draw on top of the notch instead of being covered by it)
    lv_obj_t *ear = lv_img_create(ui_ScreenPageSettings);
    lv_img_set_src(ear, &ui_img_pngblackear_png);
    lv_obj_set_width(ear, LV_SIZE_CONTENT);
    lv_obj_set_height(ear, LV_SIZE_CONTENT);
    lv_obj_set_pos(ear, 0, -142);
    lv_obj_set_align(ear, LV_ALIGN_CENTER);
    lv_obj_add_flag(ear, LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_clear_flag(ear, LV_OBJ_FLAG_SCROLLABLE);

    // ====== Title ======
    // Vertical layout note: adding the LANGUAGE row made the column too tall for
    // the 360 px circle, so every row below the title moved up by 4 px (spacing
    // 26 -> 22 px) instead of introducing scrolling. Scrolling would fight the
    // page's existing gesture navigation (swipe down = multi-gauge, L/R = back).
    lv_obj_t *title = lv_label_create(ui_ScreenPageSettings);
    lv_label_set_text(title, ui_i18n(STR_SETTINGS));
    lv_obj_set_style_text_font(title, I18N_FONT(&ui_font_FontTypoderSize20), LV_PART_MAIN);
    lv_obj_set_style_text_color(title, ui_theme_color_lv(UI_COLOR_TEXT_PRIMARY), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 24);

    // ====== Row 1: Default Page (Boot Page) ======
    lv_obj_t *label_page = lv_label_create(ui_ScreenPageSettings);
    lv_label_set_text(label_page, ui_i18n(STR_BOOT_PAGE));
    lv_obj_set_style_text_font(label_page, I18N_FONT(&ui_font_FontTypoderSize16), LV_PART_MAIN);
    lv_obj_set_style_text_color(label_page, ui_theme_color_lv(UI_COLOR_TEXT_SECONDARY), LV_PART_MAIN);
    lv_obj_align(label_page, LV_ALIGN_TOP_MID, 0, 56);

    s_roller_page = lv_roller_create(ui_ScreenPageSettings);
    lv_obj_set_style_clip_corner(s_roller_page, true, 0);
    lv_obj_clear_flag(s_roller_page, LV_OBJ_FLAG_GESTURE_BUBBLE); // don't trigger page swipe while scrolling
    lv_roller_set_options(s_roller_page, page_names, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(s_roller_page, 1);
    lv_roller_set_selected(s_roller_page, (cfg->default_page < BOOT_PAGE_COUNT) ? cfg->default_page : 0, LV_ANIM_OFF);
    lv_obj_set_width(s_roller_page, 140);
    lv_obj_set_height(s_roller_page, 30);   // explicit: font is applied by style_dark_roller below
    ui_helpers_style_dark_roller(s_roller_page, I18N_FONT(&ui_font_FontTypoderSize20));
    lv_obj_align(s_roller_page, LV_ALIGN_TOP_MID, 0, 74);
    lv_obj_add_event_cb(s_roller_page, on_page_roller_change, LV_EVENT_VALUE_CHANGED, NULL);

    // ====== Row 2: Vehicle ======
    lv_obj_t *label_vehicle = lv_label_create(ui_ScreenPageSettings);
    lv_label_set_text(label_vehicle, ui_i18n(STR_VEHICLE));
    lv_obj_set_style_text_font(label_vehicle, I18N_FONT(&ui_font_FontTypoderSize16), LV_PART_MAIN);
    lv_obj_set_style_text_color(label_vehicle, ui_theme_color_lv(UI_COLOR_TEXT_SECONDARY), LV_PART_MAIN);
    lv_obj_align(label_vehicle, LV_ALIGN_TOP_MID, 0, 110);

    // Build vehicle options dynamically from the profile table (newline separated).
    uint8_t vehicle_count = 0;
    const vehicle_profile_t *vehicle_list = vehicle_profile_get_all(&vehicle_count);
    char vehicle_names[160] = {0};
    for (uint8_t i = 0; i < vehicle_count; i++) {
        if (i > 0) strlcat(vehicle_names, "\n", sizeof(vehicle_names));
        strlcat(vehicle_names, vehicle_list[i].name, sizeof(vehicle_names));
    }

    s_roller_vehicle = lv_roller_create(ui_ScreenPageSettings);
    lv_obj_set_style_clip_corner(s_roller_vehicle, true, 0);
    lv_obj_clear_flag(s_roller_vehicle, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_roller_set_options(s_roller_vehicle, vehicle_names, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(s_roller_vehicle, 1);
    lv_roller_set_selected(s_roller_vehicle, (cfg->vehicle_profile_idx < vehicle_count) ? cfg->vehicle_profile_idx : 0, LV_ANIM_OFF);
    lv_obj_set_width(s_roller_vehicle, 210);   // wide enough for long names (e.g. "BMW X1 F48")
    lv_obj_set_height(s_roller_vehicle, 30);   // explicit: font is applied by style_dark_roller below
    ui_helpers_style_dark_roller(s_roller_vehicle, I18N_FONT(&ui_font_FontTypoderSize20));
    lv_obj_align(s_roller_vehicle, LV_ALIGN_TOP_MID, 0, 128);
    lv_obj_add_event_cb(s_roller_vehicle, on_vehicle_roller_change, LV_EVENT_VALUE_CHANGED, NULL);

    // ====== Row 3: UI Theme ======
    lv_obj_t *label_theme = lv_label_create(ui_ScreenPageSettings);
    lv_label_set_text(label_theme, ui_i18n(STR_THEME));
    lv_obj_set_style_text_font(label_theme, I18N_FONT(&ui_font_FontTypoderSize16), LV_PART_MAIN);
    lv_obj_set_style_text_color(label_theme, ui_theme_color_lv(UI_COLOR_TEXT_SECONDARY), LV_PART_MAIN);
    lv_obj_align(label_theme, LV_ALIGN_TOP_MID, 0, 164);

    // Theme options come from the generated registry, joined into an exactly
    // sized buffer — a fixed local array here used to silently truncate the
    // list once enough themes were registered.
    uint8_t theme_count = ui_theme_count();

    s_roller_theme = lv_roller_create(ui_ScreenPageSettings);
    lv_obj_set_style_clip_corner(s_roller_theme, true, 0);
    lv_obj_clear_flag(s_roller_theme, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_roller_set_options(s_roller_theme, ui_theme_names_joined(), LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(s_roller_theme, 1);
    lv_roller_set_selected(s_roller_theme, (cfg->theme_cfg.theme < theme_count) ? cfg->theme_cfg.theme : 0, LV_ANIM_OFF);
    lv_obj_set_width(s_roller_theme, 160);
    lv_obj_set_height(s_roller_theme, 30);   // explicit: font is applied by style_dark_roller below
    ui_helpers_style_dark_roller(s_roller_theme, I18N_FONT(&ui_font_FontTypoderSize20));
    lv_obj_align(s_roller_theme, LV_ALIGN_TOP_MID, 0, 182);
    lv_obj_add_event_cb(s_roller_theme, on_theme_roller_change, LV_EVENT_VALUE_CHANGED, NULL);

    // ====== Row 4: Language ======
    lv_obj_t *label_lang = lv_label_create(ui_ScreenPageSettings);
    lv_label_set_text(label_lang, ui_i18n(STR_LANGUAGE));
    lv_obj_set_style_text_font(label_lang, I18N_FONT(&ui_font_FontTypoderSize16), LV_PART_MAIN);
    lv_obj_set_style_text_color(label_lang, ui_theme_color_lv(UI_COLOR_TEXT_SECONDARY), LV_PART_MAIN);
    lv_obj_align(label_lang, LV_ALIGN_TOP_MID, 0, 218);

    s_roller_lang = lv_roller_create(ui_ScreenPageSettings);
    lv_obj_set_style_clip_corner(s_roller_lang, true, 0);
    lv_obj_clear_flag(s_roller_lang, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_roller_set_options(s_roller_lang, ui_i18n_lang_names_joined(), LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(s_roller_lang, 1);
    lv_roller_set_selected(s_roller_lang, (cfg->lang < LANG__COUNT) ? cfg->lang : 0, LV_ANIM_OFF);
    lv_obj_set_width(s_roller_lang, 100);  // just "EN" / "中文": 120 px left a long empty band
    lv_obj_set_height(s_roller_lang, 30);
    ui_helpers_style_dark_roller(s_roller_lang, I18N_FONT(&ui_font_FontTypoderSize20));
    lv_obj_align(s_roller_lang, LV_ALIGN_TOP_MID, 0, 236);
    lv_obj_add_event_cb(s_roller_lang, on_lang_roller_change, LV_EVENT_VALUE_CHANGED, NULL);

    // ====== Row 5: Brightness ======
    lv_obj_t *label_bright = lv_label_create(ui_ScreenPageSettings);
    lv_label_set_text(label_bright, ui_i18n(STR_BRIGHTNESS));
    lv_obj_set_style_text_font(label_bright, I18N_FONT(&ui_font_FontTypoderSize16), LV_PART_MAIN);
    lv_obj_set_style_text_color(label_bright, ui_theme_color_lv(UI_COLOR_TEXT_SECONDARY), LV_PART_MAIN);
    lv_obj_align(label_bright, LV_ALIGN_TOP_MID, 0, 272);

    s_slider_bright = lv_slider_create(ui_ScreenPageSettings);
    lv_obj_set_style_clip_corner(s_slider_bright, true, 0);
    lv_slider_set_range(s_slider_bright, 10, 100);
    lv_slider_set_value(s_slider_bright, cfg->brightness_day, LV_ANIM_OFF);
    lv_obj_set_width(s_slider_bright, 180);
    lv_obj_set_height(s_slider_bright, 10);
    lv_obj_align(s_slider_bright, LV_ALIGN_TOP_MID, 0, 292);
    lv_obj_set_style_bg_color(s_slider_bright, ui_theme_color_lv(UI_COLOR_ARC_TRACK), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_slider_bright, 255, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_slider_bright, ui_theme_color_lv(UI_COLOR_ARC_INDICATOR), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s_slider_bright, 255, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s_slider_bright, ui_theme_color_lv(UI_COLOR_ARC_INDICATOR), LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_slider_bright, 5, LV_PART_KNOB);
    lv_obj_clear_flag(s_slider_bright, LV_OBJ_FLAG_GESTURE_BUBBLE);      // avoid page swipe while dragging
    lv_obj_add_event_cb(s_slider_bright, on_bright_slider_change, LV_EVENT_VALUE_CHANGED, NULL);

    s_label_bright_val = lv_label_create(ui_ScreenPageSettings);
    lv_label_set_text_fmt(s_label_bright_val, "%d%%", cfg->brightness_day);
    lv_obj_set_style_text_font(s_label_bright_val, &ui_font_FontTypoderSize24, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_label_bright_val, ui_theme_color_lv(UI_COLOR_TEXT_PRIMARY), LV_PART_MAIN);
    lv_obj_align(s_label_bright_val, LV_ALIGN_TOP_MID, 0, 308);

    // ====== Row 6: RaceChrono Toggle ======
    lv_obj_t *label_rc = lv_label_create(ui_ScreenPageSettings);
    lv_label_set_text(label_rc, "RACECHRONO");   // fixed English on purpose: not translated
    lv_obj_set_style_text_font(label_rc, I18N_FONT(&ui_font_FontTypoderSize16), LV_PART_MAIN);
    lv_obj_set_style_text_color(label_rc, ui_theme_color_lv(UI_COLOR_TEXT_SECONDARY), LV_PART_MAIN);
    lv_obj_align(label_rc, LV_ALIGN_TOP_MID, -50, 344);

    s_rc_enabled = cfg->rc_enabled;
    s_btn_rc = lv_btn_create(ui_ScreenPageSettings);
    lv_obj_set_style_clip_corner(s_btn_rc, true, 0);
    lv_obj_set_size(s_btn_rc, 60, 26);
    lv_obj_align(s_btn_rc, LV_ALIGN_TOP_MID, 70, 342);
    lv_obj_set_style_bg_color(s_btn_rc, s_rc_enabled ? lv_color_hex(0x00AA55) : lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_btn_rc, 255, LV_PART_MAIN);
    lv_obj_set_style_radius(s_btn_rc, 13, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_btn_rc, 2, LV_PART_MAIN);
    s_label_rc = lv_label_create(s_btn_rc);
    lv_label_set_text(s_label_rc, s_rc_enabled ? "ON" : "OFF");   // fixed English on purpose
    lv_obj_set_style_text_font(s_label_rc, I18N_FONT(&ui_font_FontTypoderSize16), LV_PART_MAIN);
    lv_obj_set_style_text_color(s_label_rc, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_center(s_label_rc);
    lv_obj_add_event_cb(s_btn_rc, on_rc_toggle, LV_EVENT_CLICKED, NULL);

    // ====== Hint ======
    // Kept short and ASCII-only, and rendered with the i18n font rather than
    // lv_font_montserrat_12. That 12 px font has no CJK glyphs, so a Chinese hint
    // ====== Multi-gauge entry (tap to open) ======
    // Tapping this opens the triple-gauge page. A row like this replaces the old
    // swipe-down gesture, which can no longer work: a swipe now scrolls this list
    // and LVGL hands the gesture to the scroller first.
    //
    // Styled as a SOLID WHITE rounded rectangle with black text, i.e. the same
    // look the rollers use for their selected band. Note this is deliberately NOT
    // ui_helpers_style_dark_roller(): that helper paints LV_PART_MAIN dark grey
    // (0x222222) and only turns white in LV_PART_SELECTED, so borrowing it made
    // this row render grey instead of white.
    lv_obj_t *mg_btn = lv_btn_create(ui_ScreenPageSettings);
    lv_obj_set_style_clip_corner(mg_btn, true, 0);
    lv_obj_set_style_bg_color(mg_btn, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(mg_btn, 255, LV_PART_MAIN);
    lv_obj_set_style_border_width(mg_btn, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(mg_btn, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
    lv_obj_set_style_radius(mg_btn, 8, LV_PART_MAIN);
    // Height matches the rollers (30 px); width follows the label. A fixed width
    // would either clip a long translation or leave a band of empty white, so the
    // label's own width plus padding decides it. The click area ends up exactly as
    // wide as the visible white rectangle.
    lv_obj_set_size(mg_btn, LV_SIZE_CONTENT, 30);
    lv_obj_set_style_pad_hor(mg_btn, 14, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(mg_btn, 0, LV_PART_MAIN);
    lv_obj_align(mg_btn, LV_ALIGN_TOP_MID, 0, 386);
    lv_obj_clear_flag(mg_btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(mg_btn, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(mg_btn, on_multigauge_click, LV_EVENT_CLICKED, NULL);

    // The " >" that marks the row as tappable lives inside the STR_MULTI_GAUGE
    // string itself, so it appears in both languages.
    lv_obj_t *mg_lbl = lv_label_create(mg_btn);
    lv_label_set_text(mg_lbl, ui_i18n(STR_MULTI_GAUGE));
    lv_obj_set_style_text_font(mg_lbl, I18N_FONT(&ui_font_FontTypoderSize20), LV_PART_MAIN);
    lv_obj_set_style_text_color(mg_lbl, lv_color_hex(0x000000), LV_PART_MAIN);   // black on white
    lv_obj_center(mg_lbl);

    // ====== Restore factory boot animation (tap -> confirm dialog) ======
    // Same white pill row as MULTI-GAUGE above; the confirm dialog is opened
    // by on_restore_click. Tapping cancels, never restores immediately.
    lv_obj_t *restore_btn = lv_btn_create(ui_ScreenPageSettings);
    lv_obj_set_style_clip_corner(restore_btn, true, 0);
    lv_obj_set_style_bg_color(restore_btn, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(restore_btn, 255, LV_PART_MAIN);
    lv_obj_set_style_border_width(restore_btn, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(restore_btn, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
    lv_obj_set_style_radius(restore_btn, 8, LV_PART_MAIN);
    lv_obj_set_size(restore_btn, LV_SIZE_CONTENT, 30);
    lv_obj_set_style_pad_hor(restore_btn, 14, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(restore_btn, 0, LV_PART_MAIN);
    lv_obj_align(restore_btn, LV_ALIGN_TOP_MID, 0, 426);
    lv_obj_clear_flag(restore_btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(restore_btn, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(restore_btn, on_restore_click, LV_EVENT_CLICKED, NULL);

    lv_obj_t *restore_lbl = lv_label_create(restore_btn);
    lv_label_set_text(restore_lbl, ui_i18n(STR_RESTORE_BOOT_ANIM));
    lv_obj_set_style_text_font(restore_lbl, I18N_FONT(&ui_font_FontTypoderSize20), LV_PART_MAIN);
    lv_obj_set_style_text_color(restore_lbl, lv_color_hex(0x000000), LV_PART_MAIN);   // black on white
    lv_obj_center(restore_lbl);

    // ====== Bottom spacer (no caption) ======
    // A fixed-height invisible block where the old "swipe up/down" hint used to be.
    // It adds scroll travel so the last real row (MULTI-GAUGE) can be pulled fully
    // inside the circle, without printing any text at the bottom.
    lv_obj_t *bottom_gap = lv_obj_create(ui_ScreenPageSettings);
    lv_obj_remove_style_all(bottom_gap);
    lv_obj_set_size(bottom_gap, 1, 1);                 // invisible marker
    lv_obj_set_style_bg_opa(bottom_gap, 0, LV_PART_MAIN);
    lv_obj_align(bottom_gap, LV_ALIGN_TOP_MID, 0, 540);
    lv_obj_clear_flag(bottom_gap, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(bottom_gap, LV_OBJ_FLAG_SCROLLABLE);


    // Events - swipe to go back / down to multi-gauge
    lv_obj_move_foreground(ring);   // ring on top
    lv_obj_add_event_cb(ui_ScreenPageSettings, ui_event_settings_background, LV_EVENT_GESTURE, NULL);
}
