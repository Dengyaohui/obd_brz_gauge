// ================================================================
//  ui_disp_item.c — configurable data-item system implementation (extracted from ui.c)
// ================================================================

#include "ui_disp_item.h"
#include "ui_i18n.h"                 // data-item display names are localised
#include "bsp_obd_dsp/nvs_storage.h"

#include <stdio.h>
#include <string.h>

#define DISP_ITEM_ALARM_COOLDOWN_MS 30000U
#define DISP_ITEM_ALARM_OFF         32767

const disp_item_meta_t s_disp_meta[DISP_ITEM_COUNT] = {
    {"CLT", "'C", 0x44AAFF},
    {"IAT", "'C", 0x44FF88},
    {"OIL", "'C", 0xFF7722},
    {"LOD", "%", 0xFFCC00},
    {"TPS", "%", 0xFF8844},
    {"RPM", "rpm", 0x66CCFF},
    {"SPD", "km/h", 0xFFFFFF},
    {"BAT", "V", 0xAACCFF},
    {"OIP", "bar", 0xFFD166},
    {"BKT", "'C", 0xFF5A5A},
    {"BST", "bar", 0x00DD88},
    {"AFR", "", 0xFFAA00},
    // Standard OBD2 additions (order must match disp_item_t)
    {"IGN", "'", 0xFF66AA},    // ignition advance, degrees
    {"STFT", "%", 0x66FFCC},   // short-term fuel trim
    {"LTFT", "%", 0x99FF66},   // long-term fuel trim
    {"PEDAL", "%", 0xFFBB55},  // accelerator pedal
};

// Needle range per data item: nmin/nmax in natural units (used for both scale labels and needle position);
// div converts the cached raw value to natural units (BAT: mV→V, OILP/BKT: 0.1 units → integer).
const needle_scale_meta_t s_needle_scale_meta[DISP_ITEM_COUNT] = {
    [DISP_ITEM_CLT]   = {-20, 130, 1},
    [DISP_ITEM_IAT]   = {-20, 100, 1},
    [DISP_ITEM_OIL]   = {-20, 160, 1},
    [DISP_ITEM_LOAD]  = {0, 100, 1},
    [DISP_ITEM_TPS]   = {0, 100, 1},
    [DISP_ITEM_RPM]   = {0, 8000, 1},
    [DISP_ITEM_SPEED] = {0, 240, 1},
    [DISP_ITEM_BAT]   = {8, 16, 1000},
    [DISP_ITEM_OILP]  = {0, 10, 10},
    [DISP_ITEM_BKT]   = {0, 800, 10},
    // range in 0.1bar: -1.0 ~ +2.0 bar gauge pressure. The lower bound is NEGATIVE on
    // purpose: manifold vacuum is real data (a NA engine idles near -0.5 bar and a turbo
    // car reads vacuum off-boost). This used to be {0, 20, 1}, which clipped every vacuum
    // reading to zero and made the needle sit at rest whenever the engine was off-boost.
    [DISP_ITEM_BOOST] = {-10, 20, 1},
    [DISP_ITEM_AFR]   = {8, 22, 100}, // range 8.0~22.0:1, raw value ×100
    // Fuel trims swing either side of zero, so the needle needs headroom both ways.
    [DISP_ITEM_IGN]   = {-200, 600, 10}, // -20.0 .. +60.0 deg (raw is degrees x10)
    [DISP_ITEM_STFT]  = {-250, 250, 10}, // -25.0 .. +25.0 %   (raw is percent x10)
    [DISP_ITEM_LTFT]  = {-250, 250, 10},
    [DISP_ITEM_PEDAL] = {0, 1000, 10},   // 0 .. 100 %
};

bool disp_item_read_value(disp_item_t item,
                          int16_t clt, int16_t iat, int16_t oil,
                          int16_t load_pct, int16_t tps, int32_t bat_mv,
                          int16_t oilp_x10, int16_t brake_x10,
                          uint16_t rpm, uint16_t speed, int16_t boost_x10,
                          int16_t afr_x100,
                          int16_t ign_x10, int16_t stft_x10,
                          int16_t ltft_x10, int16_t pedal_x10,
                          int32_t *out)
{
    if (!out) return false;
    switch (item) {
        case DISP_ITEM_CLT: if (clt > -40) { *out = clt; return true; } return false;
        case DISP_ITEM_IAT: if (iat > -40) { *out = iat; return true; } return false;
        case DISP_ITEM_OIL: if (oil > -41) { *out = oil; return true; } return false;
        case DISP_ITEM_LOAD: if (load_pct >= 0) { *out = load_pct; return true; } return false;
        case DISP_ITEM_TPS: if (tps >= 0) { *out = tps; return true; } return false;
        case DISP_ITEM_RPM: *out = rpm; return true;
        case DISP_ITEM_SPEED: *out = speed; return true;
        case DISP_ITEM_BAT: if (bat_mv > 0) { *out = bat_mv; return true; } return false;
        case DISP_ITEM_OILP: if (oilp_x10 >= 0) { *out = oilp_x10; return true; } return false;
        case DISP_ITEM_BKT: if (brake_x10 > -1000) { *out = brake_x10; return true; } return false;
        case DISP_ITEM_BOOST: if (boost_x10 != -32768) { *out = boost_x10; return true; } return false;
        case DISP_ITEM_AFR: if (afr_x100 >= 800 && afr_x100 <= 2200) { *out = afr_x100; return true; } return false;
        // ---- Standard OBD2 additions: -32768 means "no reading yet" ----
        case DISP_ITEM_IGN:   if (ign_x10   != -32768) { *out = ign_x10;   return true; } return false;
        case DISP_ITEM_STFT:  if (stft_x10  != -32768) { *out = stft_x10;  return true; } return false;
        case DISP_ITEM_LTFT:  if (ltft_x10  != -32768) { *out = ltft_x10;  return true; } return false;
        case DISP_ITEM_PEDAL: if (pedal_x10 != -32768) { *out = pedal_x10; return true; } return false;
        default: return false;
    }
}

int32_t disp_item_sweep_value(disp_item_t item, float r)
{
    switch (item) {
        case DISP_ITEM_CLT:
        case DISP_ITEM_IAT:
        case DISP_ITEM_OIL:
            return (int32_t)(120.0f * r);
        case DISP_ITEM_LOAD:
        case DISP_ITEM_TPS:
            return (int32_t)(100.0f * r);
        case DISP_ITEM_RPM:
            return (int32_t)(8000.0f * r);   // = SWEEP_RPM_PEAK
        case DISP_ITEM_SPEED:
            return (int32_t)(999.0f * r);    // = SWEEP_SPEED_PEAK
        case DISP_ITEM_BAT:
            return (int32_t)(12000.0f + 2400.0f * r); // 12.0~14.4V
        case DISP_ITEM_OILP:
            return (int32_t)(100.0f * r); // 0.0~10.0bar (x10)
        case DISP_ITEM_BKT:
            return (int32_t)(600.0f * r); // 0.0~60.0'C (x10)
        case DISP_ITEM_BOOST:
            // Sweep across the full gauge span, INCLUDING vacuum, so the boot animation
            // starts in the same place the needle rests in reality (-1.0 ~ +2.0 bar).
            return (int32_t)(-10.0f + 30.0f * r); // -1.0~+2.0bar gauge (x10)
        case DISP_ITEM_AFR:
            return (int32_t)(800.0f + 1400.0f * r); // 8.0~22.0:1 (x100)
        // ---- Standard OBD2 additions: sweep their natural range ----
        case DISP_ITEM_IGN:
            return (int32_t)(-200.0f + 800.0f * r);   // -20.0 ~ +60.0 deg (x10)
        case DISP_ITEM_STFT:
        case DISP_ITEM_LTFT:
            return (int32_t)(-250.0f + 500.0f * r);   // -25.0 ~ +25.0 % (x10)
        case DISP_ITEM_PEDAL:
            return (int32_t)(1000.0f * r);            // 0 ~ 100 % (x10)
        default:
            return 0;
    }
}

void disp_item_set_text(lv_obj_t *label, disp_item_t item, int32_t value, bool valid)
{
    char text[32];

    if (!label) return;
    if (!valid) {
        snprintf(text, sizeof(text), "--");
    } else if (item == DISP_ITEM_BAT) {
        snprintf(text, sizeof(text), "%d.%d", (int)(value / 1000), (int)((value % 1000) / 100));
    } else if (item == DISP_ITEM_OILP) {
        int32_t abs_val = (value < 0) ? -value : value;
        snprintf(text, sizeof(text), "%d.%d", (int)(value / 10), (int)(abs_val % 10));
    } else if (item == DISP_ITEM_BKT) {
        snprintf(text, sizeof(text), "%ld", (long)(value / 10));
    } else if (item == DISP_ITEM_BOOST) {
        // gauge pressure can be negative (vacuum); show signed with one decimal, e.g. -0.6 / 1.2
        int32_t a = (value < 0) ? -value : value;
        snprintf(text, sizeof(text), "%s%d.%d", (value < 0) ? "-" : "", (int)(a / 10), (int)(a % 10));
    } else if (item == DISP_ITEM_AFR) {
        // AFR: raw value ×100, displayed as 14.7 (one decimal, same width as BAT/BOOST)
        snprintf(text, sizeof(text), "%d.%d", (int)(value / 100), (int)((value % 100) / 10));
    } else if (item == DISP_ITEM_IGN) {
        // Ignition advance, signed with one decimal: raw is degrees x10.
        // Must not use plain value/10 -- -5/10 is 0, which would print "0.5" for -0.5.
        int32_t a = (value < 0) ? -value : value;
        snprintf(text, sizeof(text), "%s%d.%d", (value < 0) ? "-" : "", (int)(a / 10), (int)(a % 10));
    } else if (item == DISP_ITEM_STFT || item == DISP_ITEM_LTFT) {
        // Fuel trim, signed integer percent (raw is percent x10, rounded to whole %)
        int32_t a = (value < 0) ? -value : value;
        snprintf(text, sizeof(text), "%s%d", (value < 0) ? "-" : "", (int)((a + 5) / 10));
    } else if (item == DISP_ITEM_PEDAL) {
        // Pedal position, whole percent
        snprintf(text, sizeof(text), "%d", (int)((value + 5) / 10));
    } else {
        snprintf(text, sizeof(text), "%ld", (long)value);
    }

    if (strcmp(lv_label_get_text(label), text) != 0) {
        lv_label_set_text(label, text);
    }
}

void disp_item_set_value_color(lv_obj_t *label, disp_item_t item, int32_t value, bool valid)
{
    if (!label) return;

    int16_t thr = nvs_chart_alarm_get((uint8_t)item);   // raw-value units; 32767=disabled
    lv_color_t color = (valid && value >= (int32_t)thr) ? lv_color_hex(0xFF4D4D) : lv_color_hex(0xFFFFFF);
    if (lv_color_to32(lv_obj_get_style_text_color(label, LV_PART_MAIN)) != lv_color_to32(color)) {
        lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    }
}

static void disp_item_set_value_color_throttled(lv_obj_t *label, disp_item_t item, int32_t value, bool valid)
{
    static uint32_t s_last_alarm_ms[DISP_ITEM_COUNT] = {0};

    if (!label) return;

    int16_t thr = nvs_chart_alarm_get((uint8_t)item);   // raw-value units; 32767=disabled
    bool over_threshold = valid && thr < DISP_ITEM_ALARM_OFF && value >= (int32_t)thr;
    bool use_cooldown = (item == DISP_ITEM_OILP || item == DISP_ITEM_BKT);
    lv_color_t color = lv_color_hex(0xFFFFFF);

    if (over_threshold) {
        color = lv_color_hex(0xFF4D4D);
        if (use_cooldown) {
            uint32_t now_ms = lv_tick_get();
            lv_color_t current_color = lv_obj_get_style_text_color(label, LV_PART_MAIN);
            bool already_red = lv_color_to32(current_color) == lv_color_to32(lv_color_hex(0xFF4D4D));

            if (already_red) {
                if (s_last_alarm_ms[item] == 0) s_last_alarm_ms[item] = now_ms;
            } else {
                uint32_t last_ms = s_last_alarm_ms[item];
                if (last_ms != 0 && (uint32_t)(now_ms - last_ms) < DISP_ITEM_ALARM_COOLDOWN_MS) {
                    color = current_color;
                } else {
                    s_last_alarm_ms[item] = now_ms;
                }
            }
        }
    }

    if (lv_color_to32(lv_obj_get_style_text_color(label, LV_PART_MAIN)) != lv_color_to32(color)) {
        lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    }
}

// Adaptive step: diff ≤ threshold steps by ±1, diff > threshold approaches proportionally
static int32_t anim_step_i32(int32_t displayed, int32_t target, int32_t threshold)
{
    int32_t diff = target - displayed;
    if (diff == 0) return displayed;
    int32_t abs_diff = (diff > 0) ? diff : -diff;
    int32_t step = (diff > 0) ? 1 : -1;

    if (abs_diff > threshold) {
        int32_t rapid = abs_diff / 3;     // eat ~33% of the gap per tick
        if (rapid < 2) rapid = 2;          // minimum 2 steps
        if (rapid > abs_diff) rapid = abs_diff;
        step = (diff > 0) ? rapid : -rapid;
    }
    return displayed + step;
}

void disp_item_update(int32_t *state, lv_obj_t *label, disp_item_t item,
                      int32_t raw, bool valid, int32_t threshold)
{
    bool was_placeholder;
    bool color_dirty = false;

    if (!state || !label) return;
    int32_t previous = *state;
    was_placeholder = (strcmp(lv_label_get_text(label), "--") == 0);
    if (valid) {
        // RPM is output directly, without the +1/+1 stepping animation: large range and fast changes — smoothing would just look "stuck"
        *state = (item == DISP_ITEM_RPM) ? raw : anim_step_i32(*state, raw, threshold);
    }
    // invalid: keep *state unchanged, avoiding a climb from 0 when data returns
    // Only rebuild the label text when the rendered value actually changed; color follows
    // the same dirty path to avoid redundant style invalidations.
    if (!valid) {
        if (!was_placeholder) {
            disp_item_set_text(label, item, *state, false);
            color_dirty = true;
        }
    } else if (was_placeholder || *state != previous) {
        disp_item_set_text(label, item, *state, valid);
        color_dirty = true;
    }
    if (color_dirty || (valid && (item == DISP_ITEM_OILP || item == DISP_ITEM_BKT))) {
        disp_item_set_value_color_throttled(label, item, *state, valid);
    }
}

const char *ui_disp_item_name(uint8_t item)
{
    if (item >= DISP_ITEM_COUNT) return "";
    // Delegates to the i18n layer: the localised display names live there, next to
    // the generated roller option list, so the roller and the gauge pages can never
    // disagree about a label.
    return ui_i18n_disp_item_name(item);
}

const char *ui_disp_item_unit(uint8_t item)
{
    if (item >= DISP_ITEM_COUNT) item = 0;
    return s_disp_meta[item].unit;
}

uint32_t ui_disp_item_color(uint8_t item)
{
    if (item >= DISP_ITEM_COUNT) item = 0;
    return s_disp_meta[item].color;
}

void ui_disp_item_range(uint8_t item, int32_t *nmin, int32_t *nmax, int32_t *div)
{
    if (item >= DISP_ITEM_COUNT) item = 0;
    const needle_scale_meta_t *ns = &s_needle_scale_meta[item];
    if (nmin) *nmin = ns->nmin;
    if (nmax) *nmax = ns->nmax;
    if (div)  *div  = ns->div;
}

const needle_scale_meta_t *ui_disp_item_scale(disp_item_t item)
{
    return &s_needle_scale_meta[item];
}
