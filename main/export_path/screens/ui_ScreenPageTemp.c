// Temperature Monitor Page
// CLT / IAT / OIL(SSM 22 10 17) - 3-row layout

#include "../ui.h"
#include "../ui_i18n.h"   // ui_i18n / I18N_FONT for the localised data-item names

// Value labels (externally accessible from timer callback)
lv_obj_t *ui_LabelCoolantTempText = NULL;
lv_obj_t *ui_LabelOilTempText     = NULL;  // real oil temp °C (SSM 22 10 17, A-40)
lv_obj_t *ui_LabelIntakeTempText  = NULL;
lv_obj_t *ui_LabelTempValue[3]    = {NULL, NULL, NULL};
lv_obj_t *ui_LabelTempName[3]     = {NULL, NULL, NULL};   // right column: name of the configured data item
lv_obj_t *ui_LabelTempDot[3]      = {NULL, NULL, NULL};   // colored dot at row start (color refreshed per data item)

// The right-hand column shows the data item's NAME (not its unit), and the coloured
// dot sitting immediately to its left identifies the item at a glance.
//
// The name text and the dot are both painted from s_disp_meta[item].color on every
// update, so the two can never drift apart -- see ui_update_metric_header() in ui.c,
// which sets the name colour and the dot colour in the same call.
//
// Width is the constraint here: the name starts at x=218 and the round bezel leaves
// roughly 130 px of usable width, i.e. about nine characters at 20 px. That is why
// the English display names are the short codes from s_disp_meta[] (CLT / OIP / BKT
// ...) rather than spelled-out labels -- "BRAKE TEMP" used to run under the bezel and
// get clipped. Keep new names within that budget.

// Helper: colored circle dot
static lv_obj_t *create_color_dot(lv_obj_t *parent, lv_color_t color, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t *dot = lv_obj_create(parent);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 10, 10);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(dot, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(dot, 255, LV_PART_MAIN);
    lv_obj_align(dot, LV_ALIGN_LEFT_MID, x, y);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return dot;
}

// Helper: create one data row (value + dot + name)
//
// Layout notes (this is what makes the row look tidy):
//   value column : widened from 110 to 150 px and shifted left from x=70 to x=62, so a
//                  3-digit RPM (font Size40 digits are ~33 px wide each -> ~99 px) plus
//                  headroom fits without clipping. Previously 110 px left almost no margin
//                  and the last glyph of 4-digit values (e.g. 1200) was cut off.
//   name column  : dot at x=205, name text starts at x=218. Roughly 130 px are left
//                  before the round bezel, so the names used here stay short (the
//                  English ones are the s_disp_meta[] codes).
static void make_row(lv_obj_t *parent, lv_obj_t **name_out, lv_obj_t **val_out,
                     lv_obj_t **dot_out, lv_coord_t cy, lv_color_t color,
                     const char *name_str)
{
    // Left column: value (widened)
    *val_out = lv_label_create(parent);
    lv_label_set_long_mode(*val_out, LV_LABEL_LONG_CLIP);   // no wrap for overly long values
    lv_label_set_text(*val_out, "--");
    lv_obj_set_style_text_font(*val_out, &ui_font_FontTypoderSize40, LV_PART_MAIN);
    lv_obj_set_style_text_color(*val_out, ui_theme_color_lv(UI_COLOR_TEXT_PRIMARY), LV_PART_MAIN);
    lv_obj_set_width(*val_out, 150);
    lv_obj_set_style_text_align(*val_out, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
    lv_obj_align(*val_out, LV_ALIGN_LEFT_MID, 62, cy);

    // Right column: dot + name. `name_str` is only the placeholder painted before the
    // first timer tick; the UI timer replaces it with the localised name of whichever
    // data item NVS maps to this row.
    *dot_out = create_color_dot(parent, color, 205, cy);

    *name_out = lv_label_create(parent);
    lv_label_set_long_mode(*name_out, LV_LABEL_LONG_CLIP);   // no wrap
    lv_label_set_text(*name_out, name_str);
    // The name is translated, so it needs the CJK-capable face in Chinese.
    lv_obj_set_style_text_font(*name_out, I18N_FONT(&ui_font_FontTypoderSize20), LV_PART_MAIN);
    lv_obj_set_style_text_color(*name_out, color, LV_PART_MAIN);
    lv_obj_set_width(*name_out, LV_SIZE_CONTENT);            // width follows the text
    lv_obj_set_style_text_align(*name_out, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
    lv_obj_align(*name_out, LV_ALIGN_LEFT_MID, 218, cy);
}

// Helper: horizontal divider line
static void make_hdiv(lv_obj_t *parent, lv_coord_t y, lv_coord_t w)
{
    lv_obj_t *div = lv_obj_create(parent);
    lv_obj_remove_style_all(div);
    lv_obj_set_size(div, w, 1);
    lv_obj_align(div, LV_ALIGN_CENTER, 0, y);
    lv_obj_set_style_bg_color(div, ui_theme_color_lv(UI_COLOR_TEXT_PRIMARY), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(div, 50, LV_PART_MAIN);
    lv_obj_clear_flag(div, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
}

void ui_ScreenPageTemp_screen_init(void)
{
    ui_ScreenPageTemp = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_ScreenPageTemp, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(ui_ScreenPageTemp, 360, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_helpers_style_screen_bg(ui_ScreenPageTemp);
    lv_obj_set_style_bg_opa(ui_ScreenPageTemp, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    // White border ring (restore original spinner@360)
    lv_obj_t *spinner_ring = ui_helpers_create_ring(ui_ScreenPageTemp, 10);   // white ring: static circular border, replaces the rotating spinner, removes the arc seam gap


    // ====== Row 1 (cy=-65): default RPM - Blue ======
    // The colour is the row's identity; the name text is filled in at runtime from
    // whichever data item NVS maps to this row.
    make_row(ui_ScreenPageTemp, &ui_LabelTempName[0], &ui_LabelTempValue[0], &ui_LabelTempDot[0], -65, lv_color_hex(0x66CCFF), "RPM");
    make_hdiv(ui_ScreenPageTemp, -30, 220);

    // ====== Row 2 (cy=+5): default CLT - Blue ======
    make_row(ui_ScreenPageTemp, &ui_LabelTempName[1], &ui_LabelTempValue[1], &ui_LabelTempDot[1], +5, lv_color_hex(0x44AAFF), "CLT");
    make_hdiv(ui_ScreenPageTemp, +40, 220);

    // ====== Row 3 (cy=+75): default AFR - Amber ======
    make_row(ui_ScreenPageTemp, &ui_LabelTempName[2], &ui_LabelTempValue[2], &ui_LabelTempDot[2], +75, lv_color_hex(0xFFAA00), "AFR");

    // Backward compatibility for existing update code
    ui_LabelCoolantTempText = ui_LabelTempValue[0];
    ui_LabelIntakeTempText = ui_LabelTempValue[1];
    ui_LabelOilTempText = ui_LabelTempValue[2];

    // Black ear image at top
    lv_obj_t *black_ear = lv_img_create(ui_ScreenPageTemp);
    lv_img_set_src(black_ear, &ui_img_pngblackear_png);
    lv_obj_set_width(black_ear, LV_SIZE_CONTENT);
    lv_obj_set_height(black_ear, LV_SIZE_CONTENT);
    lv_obj_set_x(black_ear, 0);
    lv_obj_set_y(black_ear, -142);
    lv_obj_set_align(black_ear, LV_ALIGN_CENTER);
    lv_obj_add_flag(black_ear, LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_clear_flag(black_ear, LV_OBJ_FLAG_SCROLLABLE);

    // Events
    lv_obj_move_foreground(spinner_ring);   // bring the ring to the front
    lv_obj_add_event_cb(ui_ScreenPageTemp, ui_event_temp_background, LV_EVENT_GESTURE, NULL);
}
