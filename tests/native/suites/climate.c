#include "modules/climate.h"

#include "climate_pebble.h"
#include "modules/climate_glyphs.h"
#include "modules/settings.h"
#include "modules/substratum_renderer.h"
#include "test_mocks.h"
#include "test_runner.h"

// Use the real visual dispatch without replacing the runtime suite's recording mock.
#define watchface_action_updates render_watchface_updates
#include "../../../src/modules/watchface.c"
#undef watchface_action_updates

// Suite: displayed climate text and palette.
struct Layer {
  bool unused;
};

struct Window {
  GColor background;
};

struct TextLayer {
  char text[32];
};

static const WatchfaceTextSubstratum temperature_text;
static const WatchfaceTextSubstratum location_text;
static TextLayer temperature_layer;
static TextLayer location_layer;
static Window window;

// Clar lifecycle: cleanup releases the climate module's layers after the case.
void test_climate__cleanup(
    void) {
  climate_module_destroy();
}

// Capture text at the renderer boundary. The weather icon is optional.
TextLayer* substratum_renderer_create_text_layer(
    Layer* parent,
    const WatchfaceTextSubstratum* text,
    GFont font) {
  if (text == &temperature_text) return &temperature_layer;
  if (text == &location_text) return &location_layer;
  return NULL;
}

void substratum_renderer_update_text_layer(
    TextLayer* layer,
    const char* text,
    GColor text_color) {
  snprintf(layer->text, sizeof(layer->text), "%s", text);
}

void text_layer_destroy(
    TextLayer* layer) {
  layer->text[0] = '\0';
}

Layer* substratum_renderer_create_icon_layer(
    Layer* parent,
    const WatchfaceFrame* icon,
    LayerUpdateProc update_proc) {
  return NULL;
}

void layer_destroy(
    Layer* layer) {}
void layer_mark_dirty(
    Layer* layer) {}
GRect layer_get_bounds(
    Layer* layer) {
  return (GRect){0};
}
void graphics_context_set_fill_color(
    GContext* ctx,
    GColor color) {}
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
    bool hidden) {}
void layer_set_frame(
    Layer* layer,
    GRect frame) {}
bool clock_is_24h_style(
    void) {
  return true;
}
void vibes_double_pulse(
    void) {}
void date_module_refresh(
    const ColorPalette* palette) {}
void time_module_refresh(
    const ColorPalette* palette,
    bool is_24_h) {}
void battery_module_refresh(
    const ColorPalette* palette,
    WatchfaceBatteryStratum* battery,
    void* battery_state) {}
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
  s_strata_created_mask = CLIMATE_STRATUM_MASK;
  cl_assert(climate_module_create(
      &root,
      &temperature_text,
      &location_text,
      NULL,
      &font_token,
      &font_token));
  SupportedTheme theme = settings->theme;
  watchface_load_and_apply_palette(is_theme_mixed(theme) ? theme & LIGHT_THEME_MASK : theme);

  const WatchfaceDataMask fields =
      WATCHFACE_DATA_TEMPERATURE | WATCHFACE_DATA_WEATHER_CONDITION | WATCHFACE_DATA_IS_DAY;
  WatchfaceEventData reading = {
      .received = fields,
      .parsed = fields,
      .temperature_celsius_tenths = 265,
      .weather_condition = 0,
      .is_day = 0};
  apply_climate_case_event(settings, &reading);
  cl_assert(!climate_module_get_is_day());
  cl_assert_equal_s("80°F", temperature_layer.text);
}

// Test cases.
void test_climate__celsius_display_rounding(
    void) {
  Layer root = {0};
  char font_token = 0;
  cl_assert(climate_module_create(
      &root,
      &temperature_text,
      &location_text,
      NULL,
      &font_token,
      &font_token));

  const ColorPalette palette = {.background = GColorBlack, .primary_text = GColorWhite};
  ClimateUpdate weather = {
      .received = true,
      .complete = true,
      .celsius_tenths = 194,
      .weather_condition = 3,
      .is_day = 1};
  climate_module_update_climate(&weather);
  climate_module_refresh_climate(&palette, TEMP_UNIT_C);
  cl_assert_equal_s("19°C", temperature_layer.text);

  weather.celsius_tenths = 196;
  climate_module_update_climate(&weather);
  climate_module_refresh_climate(&palette, TEMP_UNIT_C);
  cl_assert_equal_s("20°C", temperature_layer.text);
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
  cl_assert_equal_s("80°F", temperature_layer.text);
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

  cl_assert_equal_s("27°C", temperature_layer.text);
  cl_assert(!climate_module_get_is_day());
  cl_assert_equal_i(GColorBlack.argb, window.background.argb);
}
