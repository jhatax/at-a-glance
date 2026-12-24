#include "helper_computations.h"
#include "layout_blueprints.h"
#include "layout_surface.h"
#include "settings.h"
#include "watchface_components.h"
#include "watchface_layout.h"

/*
 * File invariants:
 *
 * - geometry and prepared-surface ownership only
 *   This file computes watchface geometry and writes the calculated frames into
 *   a caller-owned WatchfaceSurface.
 *
 * - blueprint-driven layout calculation
 *   Layout is derived from blueprint constants and display dimensions.
 *
 * - must-have first, optional strata second
 *   The file calculates required watchface layout first, then optional health
 *   strata, then applies the computed result to the surface.
 *
 * - no style, runtime, or lifecycle ownership
 *   Palette selection, font loading, service events, module creation, and
 *   Pebble layer lifecycle belong elsewhere.
 *
 * - no feature behavior leakage
 *   This file decides frames and alignments only. It must not interpret source
 *   state or module refresh policy.
 */

// The number of pixels that a bounding GRect needs to be larger than the
// Text-Layer within a WatchfaceText*Stratum => multiple layers can be specified
// for text to increase visual emphasis. The current count is 2.
static const uint8_t T_F_CREEP = (OVERLAPPING_TEXT_LAYER_COUNT - 1);

#ifdef PBL_HEALTH
static inline void architect_calculate_health_layout(
    WatchfaceSurface* surface) {
  if (!surface) {
    return;
  }

  // Y: anchored at the same Y for this row
  const int16_t icon_x = HELPER_ROUND_UP((int16_t)PBL_DISPLAY_WIDTH, 2) - ICON_DIMS - GAP;
  const int16_t metric_x = icon_x + ICON_DIMS + GAP;
  const int16_t steps_x_shift = HELPER_ROUND_UP(ICON_DIMS, 2);
  const int16_t steps_y = Y_MARGIN;

  // Icon
  surface->steps.icon = GRect(icon_x - steps_x_shift, steps_y, ICON_DIMS, ICON_DIMS);

  // Steps Text, set the Y to be just above the progress bar.
  // This prevents clipping for long steps on round watches.
  surface->steps.text = (WatchfaceTextSubstratum){
      .frame = GRect(
          metric_x - steps_x_shift,
          steps_y + (ICON_DIMS - TEXT_HEIGHT),
          HEALTH_TEXT_WIDTH + T_F_CREEP + steps_x_shift,
          TEXT_HEIGHT),
      .alignment = GTextAlignmentLeft,
      .font_role = WATCHFACE_FONT_ROLE_TEXT,
      .context_width = HEALTH_TEXT_WIDTH + steps_x_shift,
  };

  // Progress Bar is at the bottom and starts at the icon's X and extends
  // until the end of the text-box. Bar's width uses Progress Bar width %
  // Set the progress bar below the steps icon and text
  // Progress width = width of the icon + gap + text
  // Center horizontally
  // Start by using the module_w to save the interim width
  const int16_t module_w = ICON_DIMS + GAP + surface->steps.text.frame.size.w;
  // Set the x to be that of the icon so that the rect starts exactly where the
  // icon starts, which is the current value of module_x
  // height is HORIZ_TRACK_HEIGHT
  surface->steps.progress =
      GRect(icon_x - steps_x_shift, steps_y + ICON_DIMS, module_w, HORIZ_TRACK_HEIGHT);

  // BPM at the bottom of the screen
  const int16_t bpm_y = PBL_DISPLAY_HEIGHT - Y_MARGIN - ICON_DIMS;

  // BPM Icon
  surface->bpm.icon = GRect(icon_x, bpm_y, ICON_DIMS, ICON_DIMS);

  // BPM Text
  surface->bpm.text = (WatchfaceTextSubstratum){
      .frame = GRect(metric_x, bpm_y, HEALTH_TEXT_WIDTH + T_F_CREEP, TEXT_HEIGHT),
      .alignment = GTextAlignmentLeft,
      .font_role = WATCHFACE_FONT_ROLE_TEXT,
      .context_width = HEALTH_TEXT_WIDTH,
  };
}
#endif

static inline void place_battery_bar_vertically(
    WatchfaceSurface* surface) {
#ifdef PBL_RECT
  // Inset the x-coordinate by icon_text_gap which is equal to or greater than the gap
  // recommended by Pebble for x-margin.
  // The battery bar is on the right
  surface->battery.track = GRect(
      PBL_DISPLAY_WIDTH - (BATTERY_TRACK_MINDIM),                       // x
      HELPER_ROUND_UP((PBL_DISPLAY_HEIGHT - BATTERY_TRACK_MAXDIM), 2),  // y
      BATTERY_TRACK_MINDIM,                                             // w
      BATTERY_TRACK_MAXDIM);                                            // h
#else
  // Reducing the width and height by twice the gap establishes an even margin of width-GAP
  surface->battery.track =
      GRect(GAP, GAP, PBL_DISPLAY_WIDTH - (GAP + GAP), PBL_DISPLAY_HEIGHT - (GAP + GAP));
#endif
}

static inline void place_battery_bar_horizontally(
    WatchfaceSurface* surface,
    int16_t module_x,
    int16_t current_row_y,
    int16_t module_w) {
  // Y2: Y1 + 1/2 (height_band - height_track)
  surface->battery.track = GRect(
      module_x,
      current_row_y + HELPER_ROUND_UP((BATTERY_BAND_HEIGHT - BATTERY_TRACK_MINDIM), 2),
      module_w,
      BATTERY_TRACK_MINDIM);
}

static inline void architect_calculate_must_have_layout(
    WatchfaceSurface* surface) {
  if (!surface) {
    return;
  }

  // Avoid overlapping with battery-bar when oriented along right-margin
  const int16_t x_end = PBL_DISPLAY_WIDTH - X_MARGIN;
  // Use these transient values to establish x and y for each module
  // Time, Battery, Date are separated by stacked together, no gaps

  // TIME is center aligned text that starts at the left margin
  // Anchor current row-y using TIME_Y

  // Time
  // Current module's WIDTH (honor the left-margin), which technically is x_start
  const int16_t e2e_t_w = x_end - X_MARGIN;
  surface->time = (WatchfaceTextStratum){
      .frame = GRect(X_MARGIN, TIME_Y, e2e_t_w + T_F_CREEP, TIME_TEXT_HEIGHT),
      .alignment = GTextAlignmentCenter,
      .font_role = WATCHFACE_FONT_ROLE_TIME,
      .color_role = WATCHFACE_COLOR_ROLE_TIME,
      .context_width = e2e_t_w,
  };

  // Advance the current row's y-position by TIME's HEIGHT + GAP
  // GAP pixels create visual separation between time-text-bottom and icon-tops.
  // The Y-position of the charging bolt and BT-icon are going to be the same
  // regardless of whether the bar is horizontal or vertical
  // Anchor the status icons at the ends of the horizontal battery band in both orientations.
  const int16_t batt_row_x = HELPER_ROUND_UP((PBL_DISPLAY_WIDTH - BATTERY_TRACK_MAXDIM), 2);
  const int16_t batt_row_y = TIME_Y + TIME_TEXT_HEIGHT + GAP;
  surface->bt_icon =
      GRect(batt_row_x - BATT_BAND_ICON_DIMS, batt_row_y, BATT_BAND_ICON_DIMS, BATT_BAND_ICON_DIMS);
  surface->battery.bolt = GRect(
      batt_row_x + BATTERY_TRACK_MAXDIM,
      batt_row_y,
      BATT_BAND_ICON_DIMS,
      BATT_BAND_ICON_DIMS);

  // The BT_ICON's rectangle needs to be set before this call
  relayout_battery(surface);

  // horiz_row_offset = (next_row_h - HORIZ_TRACK_HEIGHT) / 2
  surface->horiz_rule = GRect(
      HORIZ_RULE_X,
      batt_row_y + HELPER_ROUND_UP((BATTERY_BAND_HEIGHT - HORIZ_TRACK_HEIGHT), 2),
      HORIZ_RULE_WIDTH,
      HORIZ_TRACK_HEIGHT);

  // Climate and Date
  const int16_t cli_date_y = batt_row_y + BATTERY_BAND_HEIGHT;
  // For this row, anchor use current-row's y to anchor elements
  // Climate text is at X_MARGIN
  // width split between climate and date is determined by CLIMATE_WIDTH_PERCENT
  const int16_t cli_x = X_MARGIN;
  const int16_t climate_w = HELPER_SCALE_ROUND(x_end - X_MARGIN, CLIMATE_WIDTH_PERCENT, 100);
  surface->climate.text = (WatchfaceTextSubstratum){
      .frame = GRect(cli_x, cli_date_y, climate_w + T_F_CREEP, TEXT_HEIGHT),
      .alignment = GTextAlignmentRight,
      .font_role = WATCHFACE_FONT_ROLE_TEXT,
      .context_width = climate_w,
  };

  // Icon x is offset relative to climate (module_w above)
  // Move the icon up by the delta in size between icon and text heights
  const int16_t cli_cond_x = cli_x + climate_w + GAP + T_F_CREEP;
  surface->climate.icon = GRect(cli_cond_x, cli_date_y - GAP, ICON_DIMS, ICON_DIMS);

  // Date text
  const int16_t date_x = cli_cond_x + ICON_DIMS + GAP;
  const int16_t date_w = x_end - date_x - T_F_CREEP;
  surface->date = (WatchfaceTextStratum){
      .frame = GRect(date_x, cli_date_y, date_w + T_F_CREEP, TEXT_HEIGHT),
      .alignment = GTextAlignmentCenter,
      .font_role = WATCHFACE_FONT_ROLE_DATE,
      .color_role = WATCHFACE_COLOR_ROLE_DATE,
      .context_width = date_w,
  };

  // Location text Y: adding just the text_height to the previous row will suffice
  // because the climate icon has been moved up by a few pixels.
  // The width is the same as that of time, so e2e_t_w
  surface->location = (WatchfaceTextStratum){
      .frame = GRect(X_MARGIN, cli_date_y + TEXT_HEIGHT, e2e_t_w + T_F_CREEP, TEXT_HEIGHT),
      .alignment = GTextAlignmentCenter,
      .font_role = WATCHFACE_FONT_ROLE_LOCATION,
      .context_width = e2e_t_w,
  };
}

bool layout_watchface_prepare(
    WatchfaceSurface* surface,
    uint8_t battery_orientation) {
  if (!surface) {
    return false;
  }
  // Wipe the "surface" clean
  memset(surface, 0, sizeof(*surface));
  surface->battery.is_vertical = (BATTERY_ORIENTATION_VERT_RIGHT == battery_orientation);
  architect_calculate_must_have_layout(surface);
#ifdef PBL_HEALTH
  architect_calculate_health_layout(surface);
#endif
  return true;
}

// Every component that is re-layed out should be re-framed using
// the Pebble SDK's layer_set_frame(GRect) and a layer_mark_dirty
// The BT_ICON's rectangle needs to be set before this call
inline void relayout_battery(
    WatchfaceSurface* surface) {
  if (!surface) {
    return;
  }
  if (surface->battery.is_vertical) {
    place_battery_bar_vertically(surface);
  } else {
    place_battery_bar_horizontally(
        surface,
        HELPER_ROUND_UP((PBL_DISPLAY_WIDTH - BATTERY_TRACK_MAXDIM), 2),
        TIME_Y + TIME_TEXT_HEIGHT + GAP,
        BATTERY_TRACK_MAXDIM);
  }
}
