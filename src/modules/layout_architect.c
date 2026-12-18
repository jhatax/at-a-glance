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

static const uint8_t T_F_CREEP = (OVERLAPPING_TEXT_LAYER_COUNT - 1);

#ifdef PBL_HEALTH
static inline void architect_calculate_health_layout(
    WatchfaceSurface* surface) {
  if (!surface) {
    return;
  }

  // Y: anchored at the same Y for this row
  const int16_t face_center = HELPER_ROUND_UP(PBL_DISPLAY_WIDTH, 2);
  const int16_t icon_x = face_center - (HELPER_SCALE_ROUND(ICON_DIMS, 3, 2) + GAP);
  const int16_t metric_x = icon_x + ICON_DIMS + GAP;
  int16_t current_row_y = Y_MARGIN;

  // Icon
  surface->steps.icon = GRect(icon_x, current_row_y, ICON_DIMS, ICON_DIMS);

  // Steps Text
  surface->steps.text = (WatchfaceTextSubstratum){
      .frame = GRect(metric_x, current_row_y, STEPS_TEXT_WIDTH + T_F_CREEP, DATA_TEXT_HEIGHT),
      .alignment = GTextAlignmentLeft,
      .font_role = WATCHFACE_FONT_ROLE_TEXT,
      .context_width = STEPS_TEXT_WIDTH,
  };

  // Progress Bar is at the bottom and starts at the icon's X and extends
  // until the end of the text-box. Bar's width uses Progress Bar width %
  // Set the progress bar below the steps icon and text
  // Progress width = width of the icon + gap + text
  // Center horizontally
  // Start by using the module_w to save the interim width
  current_row_y += ICON_DIMS;
  int16_t module_w = ICON_DIMS + GAP + surface->steps.text.frame.size.w;
  // Set the x to be that of the icon so that the rect starts exactly where the
  // icon starts, which is the current value of module_x
  // height is STEPS_PROGRESS_HEIGHT
  surface->steps.progress = GRect(icon_x, current_row_y, module_w, STEPS_PROGRESS_HEIGHT);

  // BPM at the bottom of the screen
  current_row_y = PBL_DISPLAY_HEIGHT - Y_MARGIN - ICON_DIMS;

  // BPM Icon
  surface->bpm.icon = GRect(icon_x, current_row_y, ICON_DIMS, ICON_DIMS);

  // BPM Text
  surface->bpm.text = (WatchfaceTextSubstratum){
      .frame = GRect(metric_x, current_row_y, BPM_TEXT_WIDTH + T_F_CREEP, DATA_TEXT_HEIGHT),
      .alignment = GTextAlignmentLeft,
      .font_role = WATCHFACE_FONT_ROLE_TEXT,
      .context_width = BPM_TEXT_WIDTH,
  };
}
#endif

static inline void place_battery_bar_vertically(
    WatchfaceSurface* surface) {
#ifdef PBL_RECT
  // Inset the x-coordinate by icon_text_gap which is equal to or greater than the gap
  // recommended by Pebble for x-margin.
  // The battery bar is on the right, so inset the bar by 2-px, established by Pebble
  surface->battery.track = GRect(
      PBL_DISPLAY_WIDTH - (BATTERY_TRACK_MINDIM + 2),  // x
      HELPER_ROUND_UP(
          (PBL_DISPLAY_HEIGHT - BATTERY_TRACK_MAXHEIGHT),
          2),                // y
      BATTERY_TRACK_MINDIM,  // w
      // total display height -
      BATTERY_TRACK_MAXHEIGHT);  // h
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
  const int16_t x_end = PBL_DISPLAY_WIDTH - BATTERY_TRACK_MINDIM;
  // Use these transient values to establish x and y for each module
  // Time, Battery, Date are separated by stacked together, no gaps

  // TIME is center aligned text that starts at the left margin
  // Anchor current row-y using TIME_Y
  int16_t current_row_y = TIME_Y;
  int16_t module_x = X_MARGIN;

  // Time
  // Current module's WIDTH (honor the left-margin)
  int16_t module_w = x_end - module_x;
  surface->time = (WatchfaceTextStratum){
      .frame = GRect(module_x, current_row_y, module_w + T_F_CREEP, TIME_TEXT_HEIGHT),
      .alignment = GTextAlignmentCenter,
      .font_role = WATCHFACE_FONT_ROLE_TIME,
      .color_role = WATCHFACE_COLOR_ROLE_TIME,
      .context_width = module_w,
  };

  // Advance the current row's y-position by TIME's HEIGHT
  // The Y-position of the charging bolt and BT-icon are going to be the same
  // regardless of whether the bar is horizontal or vertical
  // Add ICON_TEXT_GAP pixels to create visual separation between time-text-bottom and icon-tops.
  current_row_y += (TIME_TEXT_HEIGHT + GAP);
  // Anchor the status icons at the ends of the horizontal battery band in both orientations.
  // This means that the BT_ICON and battery charge indicator are
  // on either side of the BATTERY_TRACK.
  module_x = HELPER_ROUND_UP((PBL_DISPLAY_WIDTH - BATTERY_TRACK_MAXWIDTH), 2);
  surface->bt_icon = GRect(module_x - BT_ICON_DIMS, current_row_y, BT_ICON_DIMS, BATTERY_BOLT_DIMS);
  surface->battery.bolt =
      GRect(module_x + BATTERY_TRACK_MAXWIDTH, current_row_y, BATTERY_BOLT_DIMS, BATTERY_BOLT_DIMS);

  // The BT_ICON's rectangle needs to be set before this call
  relayout_battery(surface);

  // horiz_row_offset = (next_row_h - HORIZ_RULE_HEIGHT) / 2
  surface->horiz_rule = GRect(
      HORIZ_RULE_X,
      current_row_y + HELPER_ROUND_UP((BATTERY_BAND_HEIGHT - HORIZ_RULE_HEIGHT), 2),
      HORIZ_RULE_WIDTH,
      HORIZ_RULE_HEIGHT);

  // Climate and Date
  current_row_y += BATTERY_BAND_HEIGHT;
  module_x = X_MARGIN;
  // For this row, anchor use current-row's y to anchor elements
  // Climate text is at X_MARGIN
  // width split between climate and date is determined by CLIMATE_WIDTH_PERCENT
  module_w = HELPER_SCALE_ROUND(x_end - module_x, CLIMATE_WIDTH_PERCENT, 100);
  surface->climate.text = (WatchfaceTextSubstratum){
      .frame = GRect(module_x, current_row_y, module_w + T_F_CREEP, DATA_TEXT_HEIGHT),
      .alignment = GTextAlignmentRight,
      .font_role = WATCHFACE_FONT_ROLE_TEXT,
      .context_width = module_w,
  };

  // Icon x is offset relative to climate (module_w above)
  // Move the icon up by the delta in size between icon and text heights
  module_x += (module_w + GAP);
  surface->climate.icon = GRect(module_x, current_row_y - GAP, ICON_DIMS, ICON_DIMS);

  // Date text
  module_x += (ICON_DIMS + GAP);
  module_w = x_end - module_x - GAP;
  surface->date = (WatchfaceTextStratum){
      .frame = GRect(module_x, current_row_y, module_w + T_F_CREEP, DATE_TEXT_HEIGHT),
      .alignment = GTextAlignmentCenter,
      .font_role = WATCHFACE_FONT_ROLE_DATE,
      .color_role = WATCHFACE_COLOR_ROLE_DATE,
      .context_width = module_w,
  };

  // Location text Y: adding just the text_height to the previous row will suffice
  // because the climate icon has been moved up by a few pixels.
  current_row_y += DATE_TEXT_HEIGHT;
  module_w = HELPER_SCALE_ROUND(PBL_DISPLAY_WIDTH, LOCATION_TEXT_WIDTH_PERCENT, 100);
  module_x = HELPER_ROUND_UP((PBL_DISPLAY_WIDTH - module_w), 2);
  surface->location = (WatchfaceTextStratum){
      .frame = GRect(module_x, current_row_y, module_w + T_F_CREEP, LOCATION_TEXT_HEIGHT),
      .alignment = GTextAlignmentCenter,
      .font_role = WATCHFACE_FONT_ROLE_LOCATION,
      .context_width = module_w,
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
  surface->battery.is_vertical = (BATTERY_ORIENTATION_VERTICAL == battery_orientation);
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
        HELPER_ROUND_UP((PBL_DISPLAY_WIDTH - BATTERY_TRACK_MAXWIDTH), 2),
        surface->bt_icon.origin.y,
        BATTERY_TRACK_MAXWIDTH);
  }
}
