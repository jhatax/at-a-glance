#include "modules/climate.h"

#include "modules/climate_glyphs.h"
#include "modules/settings.h"
#include "modules/substratum_renderer.h"
#include "test_runner.h"

// Suite: displayed climate text.
struct Layer {
  bool unused;
};

struct TextLayer {
  char text[32];
};

static const WatchfaceTextSubstratum temperature_text;
static const WatchfaceTextSubstratum location_text;
static TextLayer temperature_layer;
static TextLayer location_layer;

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
