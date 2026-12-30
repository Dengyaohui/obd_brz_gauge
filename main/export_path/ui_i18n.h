#pragma once
// ================================================================
//  ui_i18n.h — UI text localisation (EN / ZH)
//
//  Design mirrors the Android `strings.xml` convention this project's authors
//  are used to: every user-visible string is an ID, and each language supplies
//  one table indexed by that ID. Nothing else in the code base holds UI text.
//
//  Why an enum of IDs instead of a plain array of arrays:
//    * a typo in an ID is a compile error, not a wrong string at runtime;
//    * inserting a string in the middle cannot silently shift every later one;
//    * both tables are forced to STR__COUNT entries, so a missing translation
//      is a build-time size mismatch rather than a blank label on the device.
//
//  Applying a language change REBOOTS, exactly like the theme selector does.
//  Screens are built once at boot (see ui_theme_set_active / on_theme_roller_change),
//  so a restart is the simplest reliable way to re-text every page. Re-texting live
//  would mean walking every label of every live screen and is easy to get wrong.
// ================================================================

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LANG_EN = 0,
    LANG_ZH = 1,
    LANG__COUNT
} ui_lang_t;

// Every user-visible UI string. APPEND ONLY at the end of the "new strings"
// block: the stored NVS value is the numeric language, not these IDs, so IDs
// may be reordered freely -- but keeping them append-only keeps the diffs sane.
typedef enum {
    STR_SETTINGS = 0,
    STR_BOOT_PAGE,
    STR_VEHICLE,
    STR_THEME,
    STR_LANGUAGE,
    STR_BRIGHTNESS,
    STR_RACECHRONO,
    STR_ON,
    STR_OFF,

    STR_SWIPE_DOWN_MULTIGAUGE,   // "Swipe down: multi-gauge"  (L/R: back hint)

    // Data-item names (never translated for units, but the labels are)
    STR_ITEM_CLT,
    STR_ITEM_IAT,
    STR_ITEM_OIL,
    STR_ITEM_LOAD,
    STR_ITEM_TPS,
    STR_ITEM_RPM,
    STR_ITEM_SPEED,
    STR_ITEM_BAT,
    STR_ITEM_OILP,
    STR_ITEM_BKT,
    STR_ITEM_BOOST,
    STR_ITEM_AFR,
    STR_ITEM_IGN,
    STR_ITEM_STFT,
    STR_ITEM_LTFT,
    STR_ITEM_PEDAL,

    // Localised DISPLAY names for the same 16 data items, used on the gauge pages
    // and in the data-source rollers. Separate from the IDs above on purpose:
    // those are the short ASCII codes (CLT/IAT/.../PEDAL) that appear where space
    // is tight or where the abbreviation is the convention, whereas these are the
    // human-readable names shown on the Chinese UI ("水温", "机油温度", ...).
    // UNITS are never localised - see s_disp_meta[] in ui_disp_item.c.
    STR_ITEM_CLT_Z,
    STR_ITEM_IAT_Z,
    STR_ITEM_OIL_Z,
    STR_ITEM_LOAD_Z,
    STR_ITEM_TPS_Z,
    STR_ITEM_RPM_Z,
    STR_ITEM_SPEED_Z,
    STR_ITEM_BAT_Z,
    STR_ITEM_OILP_Z,
    STR_ITEM_BKT_Z,
    STR_ITEM_BOOST_Z,
    STR_ITEM_AFR_Z,
    STR_ITEM_IGN_Z,
    STR_ITEM_STFT_Z,
    STR_ITEM_LTFT_Z,
    STR_ITEM_PEDAL_Z,

    // BLE scan page
    STR_BLE_SCAN,
    STR_FIND_MASTER,
    STR_SAVED_DEVICE,
    STR_NEARBY,
    STR_SCANNING,
    STR_TAP_TO_CONNECT,
    STR_PAIRING,
    STR_PAIRED,
    STR_PAIR_FAILED,
    STR_SAVED_REMOVED,
    STR_FOUND_DEVICES_FMT,      // "Found %d devices"
    STR_CONNECTING_FMT,         // "Connecting: %s"

    // Info / config pages
    STR_INFO,
    STR_SWIPE_RETURN,           // "Swipe up/left/right to return"
    STR_SWIPE_BACK,             // "Swipe to go back"
    STR_DATA_SOURCE,
    STR_CHART_SOURCE,
    STR_NO_SIGNAL,
    STR_OTA_MODE,
    STR_OTA_BUTTON,

    // OTA page
    STR_SLIDE_EXIT_OTA,

    // Warn pages
    STR_RPM_WARN,
    STR_OIL_WARN,
    STR_FLASH_ANIM,
    STR_LINKED_FLASH,
    STR_TEST,
    STR_OVER_REV_ALERT,
    STR_HIGH_PRESS_ALERT,
    STR_SWIPE_UP_BACK,

    // Multi gauge
    STR_MULTI_GAUGE,
    STR_INTRO,
    STR_POS,

    // OBD protocol page
    STR_OBD_PROTOCOL,

    // Page titles that had no id yet
    STR_CHART_ALARM,
    STR_OIL_PRESSURE,
    STR_STOPWATCH,        // unused placeholder kept for future pages
    STR_PAGE_GEAR,
    STR_PAGE_SPEED,
    STR_PAGE_TEMP,
    STR_PAGE_RPM,

    // OTA status line, updated at runtime by the OTA state machine
    STR_OTA_RECEIVING,
    STR_OTA_WIFI_READY,
    STR_OTA_WIFI_STARTING,
    STR_OTA_WIFI_ERROR,
    STR_OTA_PASSWORD_FMT,       // "Password: %s"

    // Chart alarm page: threshold switched off + the exit gesture hint
    STR_MAX_OFF_SWIPE_BACK,

    // OBD protocol page: confirm gesture hint
    STR_LONG_PRESS_CONFIRM,

    // Chart alarm page title: "<item name> ALARM". A format string rather than a
    // hard-coded English suffix, because appending "ALARM" to a Chinese item name
    // produced a half-translated title ("机油压力 ALARM").
    STR_ALARM_TITLE_FMT,        // "%s ALARM"

    // Multi-gauge page: the row label plus the three roller option lists.
    // The lists are newline-joined and indexed positionally by the page, so every
    // language must keep the same number of lines in the same order.
    STR_MODE,
    STR_MG_MODE_NAMES,          // "MASTER\nSLAVE\nALONE"   (index = device_role)
    STR_MG_POS_NAMES,           // "1\n2\n3"                (index = position - 1)
    STR_MG_INTRO_NAMES,         // "OFF\nRACE\nVIDEO"       (index = intro_enable)

    // Settings page: restore factory boot animation button + confirm dialog
    STR_RESTORE_BOOT_ANIM,      // settings row label
    STR_RESTORE_MSG,            // dialog body
    STR_RESTORE_CONFIRM,        // dialog confirm button
    STR_RESTORE_CANCEL,         // dialog cancel button
    STR_RESTORE_BUSY,           // shown while the partition is rewritten
    STR_RESTORE_FAILED,         // shown if the rewrite failed

    STR__COUNT
} ui_str_id_t;

// Load the saved language from NVS. Call once, early (before any screen is built).
void ui_i18n_init(void);

// Current language.
ui_lang_t ui_i18n_get(void);

// Persist the language. The caller is expected to esp_restart() afterwards so
// every already-built screen picks up the new text.
void ui_i18n_set(ui_lang_t lang);

// Look up a string. Never returns NULL: an out-of-range ID yields "" and a
// missing translation falls back to English.
const char *ui_i18n(ui_str_id_t id);

// Pick the right font for a label carrying localised text.
// In English this returns `ascii_font` unchanged. In Chinese it swaps the
// 16 / 20 / 24 px text fonts for their CJK-subset equivalents, because the stock
// fonts have no Chinese glyphs.
//
// Declared with void* so this header stays free of lvgl.h; callers assign the
// result straight into lv_obj_set_style_text_font(...), which takes a
// const lv_font_t*.
const void *ui_i18n_font(const void *ascii_font);

// Convenience wrapper so call sites read `I18N_FONT(&ui_font_FontTypoderSize20)`
// instead of casting through void* by hand.
//
// Defined here rather than copy-pasted into every page: the same four-line macro
// had been duplicated across seven files, which meant a fix to the font-swapping
// scheme had to be repeated seven times to actually take effect.
//
// Deliberately just a void*: lv_obj_set_style_text_font() takes a
// const lv_font_t*, and C converts void* to any object pointer implicitly, so
// this header needs neither lvgl.h nor a forward declaration of lv_font_t.
#define I18N_FONT(f) ((const void *)ui_i18n_font((const void *)(f)))

// Short code for the settings roller ("EN" / "中文").
const char *ui_i18n_lang_name(ui_lang_t lang);

// Newline-separated language list for lv_roller_set_options().
const char *ui_i18n_lang_names_joined(void);

// Newline-separated LOCALISED data-item names, for the "data source" rollers on
// the Temp/Info custom pages. Built dynamically (rather than a literal table in
// each page) so both rollers always agree and every language gets the right text.
const char *ui_i18n_disp_item_names_joined(void);

// Localised display name for one data item (index = disp_item_t).
// Units are NOT localised -- see s_disp_meta[] in ui_disp_item.c.
const char *ui_i18n_disp_item_name(uint8_t item);

#ifdef __cplusplus
}
#endif
