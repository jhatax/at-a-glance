#include "modules/climate.h"

#include "climate_pebble.h"
#include "modules/climate_glyphs.h"
#include "modules/helper.h"
#include "modules/settings.h"
#include "modules/substratum_renderer.h"
#include "test_mocks.h"
#include "test_runner.h"

// Use the real visual dispatch without replacing the runtime suite's recording mock.
#define watchface_dispatch render_watchface_updates
#include "../../../src/modules/watchface.c"
#undef watchface_dispatch

// Suite: displayed climate text and palette.
struct Layer {
  GRect frame;
  bool hidden;
  bool dirty;
  LayerUpdateProc update_proc;
};

struct GBitmap {
  bool allocated;
};

struct GContext {
  GColor fill_color;
};

struct Window {
  GColor background;
};

struct TextLayer {
  char text[32];
  GColor color;
};

static const WatchfaceTextSubstratum temperature_text;
static const WatchfaceTextSubstratum location_text;
static const WatchfaceTextSubstratum time_text;
static const WatchfaceTextSubstratum date_text;
static TextLayer temperature_layers[OVERLAPPING_TEXT_LAYER_COUNT];
static TextLayer location_layers[OVERLAPPING_TEXT_LAYER_COUNT];
static TextLayer time_layers[OVERLAPPING_TEXT_LAYER_COUNT];
static TextLayer date_layers[OVERLAPPING_TEXT_LAYER_COUNT];
static Layer rule_layer;
static Layer bt_layer;
static GBitmap bt_bitmap;
static unsigned int disconnect_pulses;
static Window window;

void test_climate__cleanup(
    void) {
  climate_module_destroy();
  watchface_chrome_destroy();
  time_module_destroy();
  date_module_destroy();
}

// Capture text at the renderer boundary. The weather icon is optional.
bool substratum_renderer_create_text_layers(
    Layer* parent,
    const WatchfaceTextSubstratum* text,
    TextLayer** layers,
    const uint8_t count,
    GFont font) {
  TextLayer* storage = NULL;
  if (text == &temperature_text) storage = temperature_layers;
  if (text == &location_text) storage = location_layers;
  if (text == &time_text) storage = time_layers;
  if (text == &date_text) storage = date_layers;
  if (!storage || count > OVERLAPPING_TEXT_LAYER_COUNT) return false;
  for (uint8_t i = 0; i < count; ++i) {
    layers[i] = &storage[i];
  }
  return true;
}

void substratum_renderer_update_text_layers(
    TextLayer** layers,
    const uint8_t count,
    const char* text,
    GColor text_color) {
  for (uint8_t i = 0; i < count; ++i) {
    TextLayer* layer = layers[i];
    if (!layer) continue;
    snprintf(layer->text, sizeof(layer->text), "%s", text);
    layer->color = text_color;
  }
}

void text_layer_destroy(
    TextLayer* layer) {
  if (layer) layer->text[0] = '\0';
}

Layer* substratum_renderer_create_icon_layer(
    Layer* parent,
    const WatchfaceFrame* icon,
    LayerUpdateProc update_proc) {
  if (icon != &s_surface.bt_icon) {
    return NULL;
  }
  bt_layer = (Layer){.frame = *icon, .update_proc = update_proc};
  return &bt_layer;
}

GBitmap* gbitmap_create_with_resource(
    uint32_t resource_id) {
  cl_assert_equal_i(RESOURCE_ID_BT, resource_id);
  bt_bitmap.allocated = true;
  return &bt_bitmap;
}
void gbitmap_destroy(
    GBitmap* bitmap) {
  bitmap->allocated = false;
}
bool helper_replace_color_in_bitmap(
    GBitmap* bmp,
    GColor old_color,
    GColor new_color) {
  return true;
}
void graphics_context_set_compositing_mode(
    GContext* ctx,
    GCompOp mode) {}
void substratum_renderer_draw_bitmap_in_rect(
    GContext* ctx,
    const GBitmap* bmp,
    const GRect* frame,
    GColor foreground) {}
void substratum_renderer_mark_info_outofrange(
    GContext* ctx,
    const GRect* frame,
    GColor background) {}

Layer* layer_create(
    GRect frame) {
  rule_layer = (Layer){.frame = frame};
  return &rule_layer;
}
void layer_set_update_proc(
    Layer* layer,
    LayerUpdateProc update_proc) {
  layer->update_proc = update_proc;
}
void layer_add_child(
    Layer* parent,
    Layer* child) {}
void layer_destroy(
    Layer* layer) {}
void layer_mark_dirty(
    Layer* layer) {
  layer->dirty = true;
}
GRect layer_get_bounds(
    Layer* layer) {
  return GRect(0, 0, layer->frame.size.w, layer->frame.size.h);
}
void graphics_context_set_fill_color(
    GContext* ctx,
    GColor color) {
  ctx->fill_color = color;
}
void graphics_fill_rect(
    GContext* ctx,
    GRect rect,
    uint16_t radius,
    GCornerMask corners) {}
void draw_climate_icon(
    GContext* ctx,
    const GRect* frame,
    WatchfaceBolt* bolt,
    int16_t weather_condition,
    bool is_day,
    const ClimatePalette* climate_palette) {}

// The fixture creates only the climate stratum. Capture the actual palette at the window.
void window_set_background_color(
    Window* target,
    GColor color) {
  target->background = color;
}

void layer_set_hidden(
    Layer* layer,
    bool hidden) {
  layer->hidden = hidden;
}
void layer_set_frame(
    Layer* layer,
    GRect frame) {
  layer->frame = frame;
}
bool clock_is_24h_style(
    void) {
  return true;
}
void vibes_double_pulse(
    void) {
  ++disconnect_pulses;
}
void battery_module_update(
    const BatteryChargeState* state) {}
void battery_module_refresh(
    const ColorPalette* palette,
    const WatchfaceBatteryStratum* battery) {}
#ifdef PBL_HEALTH
void bpm_module_refresh(
    const ColorPalette* palette) {}
void steps_module_refresh(
    const ColorPalette* palette,
    uint16_t steps_goal) {}
#endif

static void apply_climate_case_event(
    WatchfaceSettings* settings,
    WatchfaceEventData* data) {
  test_watchface_reset();
  watchface_apply_received_data(data, settings);
  render_watchface_updates(test_watchface.updates, &test_watchface.data);
}

static void show_night_reading(
    WatchfaceSettings* settings) {
  static Layer root;
  static char font_token;
  s_wf_window = &window;
  s_wf_settings = settings;
  s_created = MUST_HAVE_SLOTS;
  cl_assert(climate_module_create(&root, &temperature_text, NULL, &font_token));
  SupportedTheme theme = settings->theme;
  watchface_load_and_apply_palette(is_theme_mixed(theme) ? theme & LIGHT_THEME_MASK : theme);

  const WatchfaceDataMask fields =
      WATCHFACE_DATA_TEMPERATURE | WATCHFACE_DATA_WEATHER_CONDITION | WATCHFACE_DATA_IS_DAY;
  WatchfaceEventData reading = {
      .received = fields,
      .parsed = fields,
      .temperature_celsius_tenths = 265,
      .weather_condition = 0,
      .is_day = 1};
  apply_climate_case_event(settings, &reading);

  reading.is_day = 0;
  apply_climate_case_event(settings, &reading);
  cl_assert(!climate_module_get_is_day());
  cl_assert_equal_s("80°F", temperature_layers[0].text);
}

// Test cases.
void test_climate__celsius_display_rounding(
    void) {
  Layer root = {0};
  char font_token = 0;
  cl_assert(climate_module_create(&root, &temperature_text, NULL, &font_token));

  const ColorPalette palette = {.background = GColorBlack, .primary_text = GColorWhite};
  ClimateUpdate weather = {
      .received = true,
      .complete = true,
      .celsius_tenths = 194,
      .weather_condition = 3,
      .is_day = 1};
  climate_module_update_climate(&weather);
  climate_module_refresh_climate(&palette, TEMP_UNIT_C);
  cl_assert_equal_s("19°C", temperature_layers[0].text);

  weather.celsius_tenths = 196;
  climate_module_update_climate(&weather);
  climate_module_refresh_climate(&palette, TEMP_UNIT_C);
  cl_assert_equal_s("20°C", temperature_layers[0].text);
}

void test_climate__rejects_weather_code_that_would_wrap_to_clear(
    void) {
  Layer root = {0};
  char font_token = 0;
  cl_assert(climate_module_create(&root, &temperature_text, NULL, &font_token));

  const ColorPalette palette = {.background = GColorBlack, .primary_text = GColorWhite};
  ClimateUpdate weather = {
      .received = true,
      .complete = true,
      .celsius_tenths = 194,
      .weather_condition = 0,
      .is_day = 1};
  climate_module_update_climate(&weather);
  climate_module_refresh_climate(&palette, TEMP_UNIT_C);
  cl_assert_equal_s("19°C", temperature_layers[0].text);

  weather.weather_condition = 256;
  climate_module_update_climate(&weather);
  climate_module_refresh_climate(&palette, TEMP_UNIT_C);
  cl_assert_equal_s("---°C", temperature_layers[0].text);
}

void test_climate__theme_only_save_uses_stored_night(
    void) {
  WatchfaceSettings settings = {.theme = THEME_B_ON_W, .temp_unit = TEMP_UNIT_F};
  show_night_reading(&settings);

  WatchfaceEventData theme = {
      .received = WATCHFACE_DATA_THEME,
      .parsed = WATCHFACE_DATA_THEME,
      .theme = PBL_IF_COLOR_ELSE(THEME_MIXED_CEL_OX, THEME_MIXED_BW_WB)};
  apply_climate_case_event(&settings, &theme);

  GColor expected = PBL_IF_COLOR_ELSE(GColorOxfordBlue, GColorBlack);
  cl_assert_equal_i(expected.argb, window.background.argb);
  cl_assert_equal_s("80°F", temperature_layers[0].text);
}

void test_climate__unit_only_save_preserves_night_reading(
    void) {
  WatchfaceSettings settings = {.theme = THEME_MIXED_BW_WB, .temp_unit = TEMP_UNIT_F};
  show_night_reading(&settings);
  cl_assert_equal_i(GColorBlack.argb, window.background.argb);

  WatchfaceEventData unit = {
      .received = WATCHFACE_DATA_TEMP_UNIT,
      .parsed = WATCHFACE_DATA_TEMP_UNIT,
      .temp_unit = TEMP_UNIT_C};
  apply_climate_case_event(&settings, &unit);

  cl_assert_equal_s("27°C", temperature_layers[0].text);
  cl_assert(!climate_module_get_is_day());
  cl_assert_equal_i(GColorBlack.argb, window.background.argb);
}

void test_climate__location_survives_palette_repaint_and_clears_on_empty_input(
    void) {
  Layer root = {0};
  char font_token = 0;
  WatchfaceSettings settings = {.theme = THEME_B_ON_W};
  s_wf_window = &window;
  s_wf_settings = &settings;
  s_created = MUST_HAVE_SLOTS;
  cl_assert(watchface_chrome_create_location(&root, &location_text, &font_token));
  watchface_load_and_apply_palette(settings.theme);

  WatchfaceEventData location = {
      .received = WATCHFACE_DATA_LOCATION,
      .parsed = WATCHFACE_DATA_LOCATION,
      .pin = {.name = "OAKLAND", .received = true}};
  apply_climate_case_event(&settings, &location);
  cl_assert_equal_s("OAKLAND", location_layers[0].text);
  cl_assert_equal_i(GColorBlack.argb, location_layers[0].color.argb);

  WatchfaceEventData theme = {
      .received = WATCHFACE_DATA_THEME,
      .parsed = WATCHFACE_DATA_THEME,
      .theme = THEME_W_ON_B};
  apply_climate_case_event(&settings, &theme);
  cl_assert_equal_s("OAKLAND", location_layers[0].text);
  cl_assert_equal_i(GColorWhite.argb, location_layers[0].color.argb);

  location.pin.name[0] = '\0';
  apply_climate_case_event(&settings, &location);
  cl_assert_equal_s(WATCHFACE_OUTOFRANGE_TEXT, location_layers[0].text);
  cl_assert_equal_i(s_surface.style.palette->outofrange_text.argb, location_layers[0].color.argb);

  snprintf(location.pin.name, sizeof(location.pin.name), "%s", "--- CODEX BE BETTER");
  apply_climate_case_event(&settings, &location);
  cl_assert_equal_s("--- CODEX BE BETTER", location_layers[0].text);
  cl_assert_equal_i(s_surface.style.palette->primary_text.argb, location_layers[0].color.argb);

  snprintf(location.pin.name, sizeof(location.pin.name), "%s", "--");
  apply_climate_case_event(&settings, &location);
  cl_assert_equal_s("--", location_layers[0].text);
  cl_assert_equal_i(s_surface.style.palette->primary_text.argb, location_layers[0].color.argb);

  snprintf(location.pin.name, sizeof(location.pin.name), "%s", WATCHFACE_OUTOFRANGE_TEXT);
  apply_climate_case_event(&settings, &location);
  cl_assert_equal_s(WATCHFACE_OUTOFRANGE_TEXT, location_layers[0].text);
  cl_assert_equal_i(s_surface.style.palette->outofrange_text.argb, location_layers[0].color.argb);

  snprintf(location.pin.name, sizeof(location.pin.name), "%s", "OAKLAND");
  apply_climate_case_event(&settings, &location);
  watchface_chrome_destroy();
  watchface_load_and_apply_palette(settings.theme);
  cl_assert(watchface_chrome_create_location(&root, &location_text, &font_token));
  watchface_chrome_refresh_location();
  cl_assert_equal_s(WATCHFACE_OUTOFRANGE_TEXT, location_layers[0].text);
  cl_assert_equal_i(s_surface.style.palette->outofrange_text.argb, location_layers[0].color.argb);
}

void test_climate__horizontal_rule_uses_orientation_and_palette(
    void) {
  Layer root = {0};
  WatchfaceSettings settings = {.theme = THEME_B_ON_W};
  const WatchfaceFrame frame = GRect(15, 30, 100, 1);
  const WatchfaceEventData data = {0};
  GContext ctx = {0};

  s_wf_window = &window;
  s_wf_settings = &settings;
  s_created = MUST_HAVE_SLOTS;
  cl_assert(watchface_chrome_create_horiz_rule(&root, &frame));
  cl_assert(rule_layer.hidden);
  watchface_load_and_apply_palette(settings.theme);

  s_surface.battery.is_vertical = true;
  const WFElementUpdateFlag rule_refresh = WF_SLOT_BIT(SLOT_HORIZ_RULE);
  render_watchface_updates(rule_refresh, &data);
  cl_assert(!rule_layer.hidden);
  cl_assert(rule_layer.update_proc);
  rule_layer.update_proc(&rule_layer, &ctx);
  cl_assert_equal_i(GColorBlack.argb, ctx.fill_color.argb);

  settings.theme = THEME_W_ON_B;
  const WFElementUpdateFlag repaint = WF_SLOT_BIT(SLOT_REPAINT);
  render_watchface_updates(repaint, &data);
  cl_assert(!rule_layer.hidden);
  rule_layer.update_proc(&rule_layer, &ctx);
  cl_assert_equal_i(GColorWhite.argb, ctx.fill_color.argb);

  s_surface.battery.is_vertical = false;
  render_watchface_updates(rule_refresh, &data);
  cl_assert(rule_layer.hidden);
}

void test_climate__bluetooth_repaint_does_not_replay_disconnect(
    void) {
  Layer root = {0};
  WatchfaceSettings settings = {.theme = THEME_B_ON_W};
  bool connected = false;
  const WatchfaceEventData data = {.event_context = &connected};
  s_wf_window = &window;
  s_wf_settings = &settings;
  s_created = MUST_HAVE_SLOTS;
  WF_SET(s_created, SLOT_BLUETOOTH);
  s_surface.bt_icon = GRect(20, 30, 12, 12);
  cl_assert(watchface_chrome_create_bt(&root, &s_surface.bt_icon));
  cl_assert(bt_layer.hidden);
  watchface_load_and_apply_palette(settings.theme);

  test_pebble.connected = true;
  WFElementUpdateFlag connection = WF_SLOT_BIT(SLOT_BLUETOOTH);
  const WFElementUpdateFlag repaint = WF_SLOT_BIT(SLOT_REPAINT);
  render_watchface_updates(connection, &data);
  cl_assert(!bt_layer.hidden);
  cl_assert(bt_layer.dirty);
  cl_assert_equal_i(1, disconnect_pulses);

  settings.theme = THEME_W_ON_B;
  bt_layer.dirty = false;
  render_watchface_updates(repaint, &data);
  cl_assert(!bt_layer.hidden);
  cl_assert(bt_layer.dirty);
  cl_assert_equal_i(1, disconnect_pulses);

  connected = true;
  test_pebble.connected = false;
  render_watchface_updates(repaint, &data);
  cl_assert(!bt_layer.hidden);
  cl_assert_equal_i(20, bt_layer.frame.origin.x);
  cl_assert_equal_i(1, disconnect_pulses);

  WF_SET(connection, SLOT_REPAINT);
  render_watchface_updates(connection, &data);
  cl_assert(bt_layer.hidden);
  cl_assert_equal_i(1, disconnect_pulses);

  watchface_chrome_destroy();
  cl_assert(!bt_bitmap.allocated);
}

void test_climate__clock_and_date_draw_from_the_tick_snapshot(
    void) {
  Layer root = {0};
  char font_token = 0;
  WatchfaceSettings settings = {.theme = THEME_B_ON_W};
  s_wf_window = &window;
  s_wf_settings = &settings;
  s_created = MUST_HAVE_SLOTS;
  cl_assert(time_module_create(&root, &time_text, &font_token));
  cl_assert(date_module_create(&root, &date_text, &font_token));
  watchface_load_and_apply_palette(settings.theme);

  WatchfaceEventData data = {.parsed = WATCHFACE_DATA_TIME_TICK | WATCHFACE_DATA_DATE_TICK};
  apply_climate_case_event(&settings, &data);
  cl_assert(strchr(time_layers[0].text, ':'));
  cl_assert(date_layers[0].text[0] != '\0');

  struct tm local_time = {.tm_hour = 21, .tm_min = 7, .tm_wday = 1, .tm_mday = 14, .tm_mon = 11};
  WatchfaceTickData tick = {.local_time = &local_time, .is_24h = false};
  data.event_context = &tick;
  apply_climate_case_event(&settings, &data);
  cl_assert_equal_s("9:07", time_layers[0].text);
  cl_assert_equal_s("Mon 14 DEC", date_layers[0].text);

  local_time.tm_hour = 5;
  local_time.tm_mday = 15;
  tick.is_24h = true;
  settings.theme = THEME_W_ON_B;
  const WatchfaceEventData no_tick = {0};
  render_watchface_updates((WFElementUpdateFlag)WF_SLOT_BIT(SLOT_REPAINT), &no_tick);
  cl_assert_equal_s("9:07", time_layers[0].text);
  cl_assert_equal_s("Mon 14 DEC", date_layers[0].text);

  data.parsed = WATCHFACE_DATA_TIME_TICK;
  apply_climate_case_event(&settings, &data);
  cl_assert_equal_s("05:07", time_layers[0].text);
  cl_assert_equal_s("Mon 14 DEC", date_layers[0].text);
}
