#include "watchface_chrome.h"

#include "helper.h"
#include "substratum_renderer.h"

static TextLayer* s_location_layer = NULL;
static char s_location_buffer[WATCHFACE_EVENT_LOCATION_BUFFER_SIZE] = WATCHFACE_OUTOFRANGE_TEXT;
static Layer* s_horiz_rule_layer = NULL;
static GColor s_horiz_rule_color;
static GBitmap* s_bt_icon = NULL;
static Layer* s_bt_layer = NULL;
static const ColorPalette* s_bt_palette = NULL;
static GColor s_bt_icon_color;

bool watchface_chrome_create_location(
    Layer* watchface,
    const WatchfaceTextSubstratum* location,
    GFont location_font) {
  if (!watchface || !location || !location_font) {
    return false;
  }

  s_location_layer = substratum_renderer_create_text_layer(watchface, location, location_font);
  if (!s_location_layer) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create location layer");
    return false;
  }

  return true;
}

void watchface_chrome_update_location(
    const LocationUpdate* location) {
  if (!location || !location->received) {
    return;
  }

  const char* name = location->name[0] ? location->name : WATCHFACE_OUTOFRANGE_TEXT;
  snprintf(s_location_buffer, sizeof(s_location_buffer), "%s", name);
}

void watchface_chrome_refresh_location(
    const ColorPalette* palette) {
  if (!palette || !s_location_layer) {
    return;
  }

  bool no_location =
      !(strncmp(s_location_buffer, WATCHFACE_OUTOFRANGE_TEXT, strlen(WATCHFACE_OUTOFRANGE_TEXT)));
  substratum_renderer_update_text_layer(
      s_location_layer,
      s_location_buffer,
      no_location ? palette->outofrange_text : palette->primary_text);
}

static void horiz_rule_update_proc(
    Layer* layer,
    GContext* ctx) {
  graphics_context_set_fill_color(ctx, s_horiz_rule_color);
  graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
}

bool watchface_chrome_create_horiz_rule(
    Layer* watchface,
    const WatchfaceFrame* frame) {
  if (!watchface || !frame) {
    return false;
  }

  s_horiz_rule_layer = layer_create(*frame);
  if (!s_horiz_rule_layer) {
    return false;
  }

  layer_set_update_proc(s_horiz_rule_layer, horiz_rule_update_proc);
  layer_set_hidden(s_horiz_rule_layer, true);
  layer_add_child(watchface, s_horiz_rule_layer);
  return true;
}

void watchface_chrome_refresh_horiz_rule(
    const ColorPalette* palette,
    bool is_battery_vertical) {
  if (!palette || !s_horiz_rule_layer) {
    return;
  }

  s_horiz_rule_color = palette->primary_text;
  layer_set_hidden(s_horiz_rule_layer, !is_battery_vertical);
  layer_mark_dirty(s_horiz_rule_layer);
}

static void bt_icon_draw(
    Layer* layer,
    GContext* ctx) {
  if (!layer || !ctx || !s_bt_icon || !s_bt_palette) {
    return;
  }

  GRect bounds = layer_get_bounds(layer);
  GColor background = s_bt_palette->background;
  graphics_context_set_fill_color(ctx, background);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  GColor icon_color = s_bt_palette->outofrange_text;
  if (!HELPER_COLOR_EQUAL(s_bt_icon_color, icon_color) &&
      helper_replace_color_in_bitmap(s_bt_icon, s_bt_icon_color, icon_color)) {
    s_bt_icon_color = icon_color;
  }
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  substratum_renderer_draw_bitmap_in_rect(ctx, s_bt_icon, &bounds, s_bt_palette->primary_text);
  substratum_renderer_mark_info_outofrange(ctx, &bounds, s_bt_icon_color, background);
}

bool watchface_chrome_create_bt(
    Layer* root,
    const WatchfaceFrame* frame) {
  if (!root || !frame) {
    return false;
  }

  s_bt_icon = gbitmap_create_with_resource(RESOURCE_ID_BT);
  if (!s_bt_icon) {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Failed to create No Bluetooth icon bitmap");
    return false;
  }
  s_bt_icon_color = GColorBlack;

  s_bt_layer = substratum_renderer_create_icon_layer(root, frame, bt_icon_draw);
  if (!s_bt_layer) {
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Failed to create No Bluetooth icon layer");
    gbitmap_destroy(s_bt_icon);
    s_bt_icon = NULL;
    return false;
  }

  layer_set_hidden(s_bt_layer, true);
  return true;
}

void watchface_chrome_update_bt_connection(
    void) {
  if (!s_bt_layer) {
    return;
  }

  bool connected = connection_service_peek_pebble_app_connection();
  layer_set_hidden(s_bt_layer, connected);
  // Pulse should only be played when data is updated vs. when icon is shown
  if (!connected) {
    vibes_double_pulse();
  }
}

void watchface_chrome_refresh_bt(
    const ColorPalette* palette,
    const WatchfaceFrame* frame) {
  if (!palette || !s_bt_layer || !frame) {
    return;
  }

  s_bt_palette = palette;
  layer_set_frame(s_bt_layer, *frame);
  layer_mark_dirty(s_bt_layer);
}

void watchface_chrome_destroy(
    void) {
  if (s_location_layer) {
    text_layer_destroy(s_location_layer);
    s_location_layer = NULL;
  }
  memset(s_location_buffer, 0, sizeof(s_location_buffer));

  if (s_horiz_rule_layer) {
    layer_destroy(s_horiz_rule_layer);
    s_horiz_rule_layer = NULL;
  }

  if (s_bt_layer) {
    layer_destroy(s_bt_layer);
    s_bt_layer = NULL;
  }
  if (s_bt_icon) {
    gbitmap_destroy(s_bt_icon);
    s_bt_icon = NULL;
  }
  s_bt_palette = NULL;
}
