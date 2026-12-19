#include "battery.h"

#include "helper_computations.h"
#include "layout_blueprints.h"
#include "substratum_renderer.h"

typedef struct {
  GColor background;
  GColor track;
  GColor normal;
  GColor medium;
  GColor critical;
  GColor pluggedin;
} BatteryPalette;

static BatteryPalette s_battery_palette = {0};

static Layer* s_battery_track_layer = NULL;
static Layer* s_battery_bolt_layer = NULL;
static WatchfaceBolt s_charging_bolt = {0};

static BatteryChargeState s_battery_state = {0};
static bool s_battery_is_vertical = false;

static const BatteryPalette c_dark_battery_palette = {
    .track = GColorDarkGray,
    .medium = PBL_IF_COLOR_ELSE(GColorYellow, GColorWhite),
    .critical = PBL_IF_COLOR_ELSE(GColorRed, GColorWhite),
    .pluggedin = PBL_IF_COLOR_ELSE(GColorBrightGreen, GColorWhite),
};

static const BatteryPalette c_light_battery_palette = {
    .track = GColorLightGray,
    .medium = PBL_IF_COLOR_ELSE(GColorVividViolet, GColorBlack),
    .critical = PBL_IF_COLOR_ELSE(GColorRed, GColorBlack),
    .pluggedin = PBL_IF_COLOR_ELSE(GColorIslamicGreen, GColorBlack),
};

static void battery_update_palette(const ColorPalette* palette);
static GColor calculate_battery_color(int16_t percent);

static void battery_update_palette(
    const ColorPalette* palette) {
  const BatteryPalette* template =
      palette->is_light_mode ? &c_light_battery_palette : &c_dark_battery_palette;

  if (MODULE_PALETTE_LOADED(s_battery_palette)) {
    // We know that light-mode and dark-mode have different backgrounds
    if (HELPER_COLOR_EQUAL(s_battery_palette.background, palette->background)) {
      // The palette doesn't need to be updated
      return;
    }
  }
  // Two possibilities:
  // 1. First time the palette is being initialized
  // 2. The palette has changed
  s_battery_palette = *template;
  s_battery_palette.background = palette->background;
  s_battery_palette.normal = palette->primary_text;
}

static GColor calculate_battery_color(
    int16_t percent) {
  if (!MODULE_PALETTE_LOADED(s_battery_palette)) {
    return WATCHFACE_UNINITIALIZED_TEXT_COLOR;
  }

  if (s_battery_state.is_plugged) {
    return s_battery_palette.pluggedin;
  }

  if (percent > 50) {
    return s_battery_palette.normal;
  }
  if (percent > 20) {
    return s_battery_palette.medium;
  }

  return s_battery_palette.critical;
}

static void battery_track_update_proc(
    Layer* layer,
    GContext* ctx);
static void battery_bolt_update_proc(
    Layer* layer,
    GContext* ctx);

#ifdef PBL_ROUND
static const int16_t PIE_SLICE = HELPER_SCALE_ROUND(BATTERY_TRACK_MAXDIM_PERCENT, 180, 100);
static const int16_t DEGREE_OFFSET = HELPER_ROUND_UP((180 - PIE_SLICE), 2);
static const int16_t BOTTOM_DEGREE = DEG_TO_TRIGANGLE(180 - DEGREE_OFFSET);

static void update_round_vertical_track_fill(
    Layer* layer,
    GContext* ctx,
    const uint8_t charge_percent) {
  // Let's calculate the top and bottom angle if this were to be a full battery
  uint16_t top = DEGREE_OFFSET;
  // Erase the battery background so that the latest percent is displayed
  graphics_context_set_fill_color(ctx, s_battery_palette.track);
  GRect battery_track = layer_get_bounds(layer);
  graphics_fill_radial(
      ctx,
      battery_track,
      GOvalScaleModeFitCircle,
      BATTERY_TRACK_MINDIM,
      DEG_TO_TRIGANGLE(top),
      BOTTOM_DEGREE);

  // Now fill the inside of the track up to the charge width.
  // Calculate the top based on the current charge_percent
  top += HELPER_SCALE_ROUND(PIE_SLICE, (100 - charge_percent), 100);
  graphics_context_set_fill_color(ctx, calculate_battery_color(charge_percent));
  graphics_fill_radial(
      ctx,
      grect_inset(battery_track, GEdgeInsets(BATTERY_TRACK_FILL_INSET)),
      GOvalScaleModeFitCircle,
      BATTERY_TRACK_MINDIM - BATTERY_TRACK_FILL_INSET - BATTERY_TRACK_FILL_INSET,
      DEG_TO_TRIGANGLE(top),
      BOTTOM_DEGREE);
}
#endif

static void battery_track_update_proc(
    Layer* layer,
    GContext* ctx) {
  if (!layer || !ctx || !MODULE_PALETTE_LOADED(s_battery_palette)) {
    return;
  }

  const uint8_t charge_percent = s_battery_state.charge_percent;
#ifdef PBL_ROUND
  if (s_battery_is_vertical) {
    update_round_vertical_track_fill(layer, ctx, charge_percent);
    return;
  }
#endif

  const GRect bounds = layer_get_bounds(layer);
  GRect fill = grect_inset(bounds, GEdgeInsets(BATTERY_TRACK_FILL_INSET));
  if (s_battery_is_vertical) {
    const uint16_t height =
        HELPER_CLAMP_MIN(HELPER_SCALE_ROUND(fill.size.h, charge_percent, 100), 1);
    fill.origin.y += fill.size.h - height;
    fill.size.h = height;
  } else {
    fill.size.w = HELPER_CLAMP_MIN(HELPER_SCALE_ROUND(fill.size.w, charge_percent, 100), 1);
  }
  const GColor fill_color = calculate_battery_color(charge_percent);

  // Draw the battery track
  graphics_context_set_fill_color(ctx, s_battery_palette.track);
  graphics_fill_rect(ctx, bounds, 2, GCornerNone);

  graphics_context_set_fill_color(ctx, fill_color);
  graphics_fill_rect(ctx, fill, 2, GCornerNone);
}

static void battery_bolt_update_proc(
    Layer* layer,
    GContext* ctx) {
  if (!layer || !ctx || !MODULE_PALETTE_LOADED(s_battery_palette)) {
    return;
  }
  GRect bounds = layer_get_bounds(layer);
  substratum_renderer_draw_filled_bolt(
      ctx,
      &bounds,
      &s_charging_bolt,
      s_battery_palette.background,
      s_battery_palette.pluggedin);
}

bool battery_module_create(
    Layer* root,
    const WatchfaceBatteryStratum* battery) {
  if (!root || !battery) {
    return false;
  }

  s_battery_is_vertical = battery->is_vertical;

  s_battery_track_layer = layer_create(battery->track);
  if (!s_battery_track_layer) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create battery track layer");
    return false;
  }
  layer_set_update_proc(s_battery_track_layer, battery_track_update_proc);
  layer_add_child(root, s_battery_track_layer);

  s_battery_state = battery_state_service_peek();

  s_battery_bolt_layer = layer_create(battery->bolt);
  if (s_battery_bolt_layer) {
    layer_set_update_proc(s_battery_bolt_layer, battery_bolt_update_proc);
    layer_add_child(root, s_battery_bolt_layer);
    s_charging_bolt = (WatchfaceBolt){0};
  } else {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create battery bolt layer");
    return false;
  }

  return true;
}

void battery_module_destroy() {
  if (s_battery_bolt_layer) {
    layer_destroy(s_battery_bolt_layer);
    s_battery_bolt_layer = NULL;
  }
  s_charging_bolt = (WatchfaceBolt){0};

  if (s_battery_track_layer) {
    layer_destroy(s_battery_track_layer);
    s_battery_track_layer = NULL;
  }
  s_battery_state = (BatteryChargeState){0};
  s_battery_palette = (BatteryPalette){0};
  s_battery_is_vertical = false;
}

void battery_module_update(
    const BatteryChargeState* state) {
  if (state) {
    s_battery_state = *state;
  }
}

void battery_module_refresh(
    const ColorPalette* palette,
    const WatchfaceBatteryStratum* battery) {
  if (!palette) {
    return;
  }
  battery_update_palette(palette);
  if (s_battery_is_vertical != battery->is_vertical) {
    s_battery_is_vertical = battery->is_vertical;
    layer_set_frame(s_battery_track_layer, battery->track);
  }
  if (s_battery_bolt_layer) {
    layer_set_hidden(s_battery_bolt_layer, !(s_battery_state.is_plugged));
  }
  layer_mark_dirty(s_battery_bolt_layer);
  layer_mark_dirty(s_battery_track_layer);
}
