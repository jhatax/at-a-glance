#include "climate.h"

#include "climate_glyphs.h"
#include "helper_computations.h"
#include "settings.h"
#include "substratum_renderer.h"

#define MAX_TEMPERATURE_STR_LEN 16

// Temperature constants
static const int16_t WEATHER_TEMP_MIN_CELSIUS_TENTHS = -1600;
static const int16_t WEATHER_TEMP_MAX_CELSIUS_TENTHS = 1600;
static const int16_t WEATHER_TEMP_OUTOFRANGE = WEATHER_TEMP_MIN_CELSIUS_TENTHS - 1;

#define TEMPERATURE_IS_VALID(cel_tenths) \
  (HELPER_VALUE_IN_RANGE(                \
      (cel_tenths),                      \
      WEATHER_TEMP_MIN_CELSIUS_TENTHS,   \
      WEATHER_TEMP_MAX_CELSIUS_TENTHS))

// Weather AppMessage wire sentinels. PebbleKit JS mirrors these values when
// weather is unavailable; do not change them without updating both sides of
// the transport contract.
static const int8_t CLIMATE_CONDITION_OUTOFRANGE = -1;
static const int8_t CLIMATE_CONDITION_MIN = 0;
static const int8_t CLIMATE_CONDITION_MAX = 99;

// This macro should reside here where the condition ranges is defined vs. in climate.c
#define CLIMATE_CONDITION_IS_VALID(cond) \
  (HELPER_VALUE_IN_RANGE((int8_t)(cond), CLIMATE_CONDITION_MIN, CLIMATE_CONDITION_MAX))

// Initialize static variables to known starting state values
static Layer* s_climate_icon_layer = NULL;
static TextLayer* s_temperature_layers[OVERLAPPING_TEXT_LAYER_COUNT];
static char s_temperature_buffer[MAX_TEMPERATURE_STR_LEN] = {0};
static int16_t s_temp_celsius_tenths = WEATHER_TEMP_OUTOFRANGE;
static int8_t s_weather_condition = CLIMATE_CONDITION_OUTOFRANGE;
// In the event that is_day isn't set, we want to show day icons and the light theme
// Kept in sync with the product decision in `watchface.c`.
static bool s_is_day = true;
static WatchfaceBolt s_lightning_bolt = {0};

static ClimatePalette s_climate_palette = {0};

static bool s_climate_is_available = false;
static bool format_temperature(
    char* buf,
    size_t buflen,
    uint8_t temp_unit);
static const ClimatePalette c_dark_climate_palette = {
    .sun = PBL_IF_COLOR_ELSE(GColorChromeYellow, GColorWhite),
    .cold = GColorWhite,
    .cloud = PBL_IF_COLOR_ELSE(GColorElectricBlue, GColorWhite),
    .clear_ring = PBL_IF_COLOR_ELSE(GColorBabyBlueEyes, GColorLightGray),
    .clear_fill = PBL_IF_COLOR_ELSE(GColorBabyBlueEyes, GColorDarkGray),
};

static const ClimatePalette c_light_climate_palette = {
    .sun = PBL_IF_COLOR_ELSE(GColorWindsorTan, GColorBlack),
    .cold = GColorDarkGray,
    .cloud = PBL_IF_COLOR_ELSE(GColorBlue, GColorBlack),
    .clear_ring = GColorDarkGray,
    .clear_fill = GColorLightGray,
};

static void climate_module_update_palette(
    const ColorPalette* palette) {
  const ClimatePalette* template =
      palette->is_light_mode ? &c_light_climate_palette : &c_dark_climate_palette;

  if (MODULE_PALETTE_LOADED(s_climate_palette)) {
    if (HELPER_COLOR_EQUAL(s_climate_palette.background, palette->background)) {
      // The palette doesn't need to be updated
      return;
    }
  }
  // Two possibilities:
  // 1. First time the palette is being initialized
  // 2. The palette has changed
  s_climate_palette = *template;
  s_climate_palette.background = palette->background;
  s_climate_palette.normal = palette->primary_text;
  s_climate_palette.outofrange = palette->outofrange_text;
}

static bool format_temperature(
    char* buf,
    size_t buflen,
    uint8_t temp_unit) {
  if (!buf || buflen == 0 || !MODULE_PALETTE_LOADED(s_climate_palette)) {
    return false;
  }

  if (!(TEMPERATURE_IS_VALID(s_temp_celsius_tenths))) {
    const char* unit_text = HELPER_IF_ELSE((temp_unit == TEMP_UNIT_C), "°C", "°F");
    snprintf(buf, buflen, "%s%s", WATCHFACE_OUTOFRANGE_TEXT, unit_text);
    return false;
  }

  if (temp_unit == TEMP_UNIT_F) {
    int f_whole = HELPER_ROUND_UP((s_temp_celsius_tenths * 9 + 1600), 50);
    snprintf(buf, buflen, "%d°F", f_whole);
  } else {
    int c_whole = HELPER_ROUND_UP(s_temp_celsius_tenths, 10);
    snprintf(buf, buflen, "%d°C", c_whole);
  }

  return true;
}

static void climate_icon_update_proc(
    Layer* layer,
    GContext* ctx) {
  if (!layer || !ctx || !MODULE_PALETTE_LOADED(s_climate_palette)) {
    return;
  }

  GRect bounds = layer_get_bounds(layer);

  graphics_context_set_fill_color(ctx, s_climate_palette.background);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  if (!s_climate_is_available) {
    s_weather_condition = CLIMATE_CONDITION_OUTOFRANGE;
  }

  draw_climate_icon(
      ctx,
      &bounds,
      &s_lightning_bolt,
      s_weather_condition,
      s_is_day,
      &s_climate_palette);
}

static inline bool use_wallclock_is_day() {
  const time_t now = time(NULL);
  const int hour = localtime(&now)->tm_hour;
  return (hour >= 7 && hour < 19);
}

// APIs called by other components of the watchface
bool climate_module_create(
    Layer* root,
    const WatchfaceTextSubstratum* temp,
    const WatchfaceFrame* condition,
    GFont text_font) {
  if (!root || !temp || !text_font) {
    return false;
  }

  if (!substratum_renderer_create_text_layers(
          root,
          temp,
          s_temperature_layers,
          OVERLAPPING_TEXT_LAYER_COUNT,
          text_font)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create climate temperature layers");
    return false;
  }

  if (condition) {
    s_climate_icon_layer =
        substratum_renderer_create_icon_layer(root, condition, climate_icon_update_proc);

    if (!s_climate_icon_layer) {
      APP_LOG(APP_LOG_LEVEL_DEBUG, "Failed to create climate condition icon");
    } else {
      s_lightning_bolt = (WatchfaceBolt){0};
    }
  }

  s_is_day = use_wallclock_is_day();

  return true;
}

void climate_module_destroy() {
  if (s_climate_icon_layer) {
    layer_destroy(s_climate_icon_layer);
    s_climate_icon_layer = NULL;
    s_lightning_bolt = (WatchfaceBolt){0};
  }
  for (uint8_t i = 0; i < OVERLAPPING_TEXT_LAYER_COUNT; ++i) {
    text_layer_destroy(s_temperature_layers[i]);
  }
  memset(s_temperature_layers, 0, sizeof(s_temperature_layers));

  s_temp_celsius_tenths = WEATHER_TEMP_OUTOFRANGE;
  s_climate_is_available = false;
  s_is_day = true;
  s_weather_condition = CLIMATE_CONDITION_OUTOFRANGE;
  memset(s_temperature_buffer, 0, sizeof(s_temperature_buffer));
  s_climate_palette = (ClimatePalette){0};
}

void climate_module_update_climate(
    const ClimateUpdate* update) {
  if (!update) {
    return;
  }

  int celsius_tenths = update->celsius_tenths;
  int weather_condition = update->weather_condition;
  int is_day = update->is_day;
  if (update->complete && TEMPERATURE_IS_VALID(celsius_tenths) &&
      CLIMATE_CONDITION_IS_VALID(weather_condition)) {
    s_is_day = HELPER_VALUE_IN_RANGE(is_day, 0, 1) ? (1 == is_day) : use_wallclock_is_day();
    s_temp_celsius_tenths = celsius_tenths;
    s_weather_condition = (int8_t)weather_condition;
  } else {
    s_temp_celsius_tenths = WEATHER_TEMP_OUTOFRANGE;
    s_weather_condition = CLIMATE_CONDITION_OUTOFRANGE;
    s_is_day = true;
  }
}

void climate_module_refresh_climate(
    const ColorPalette* palette,
    uint8_t temp_unit) {
  if (!palette) {
    return;
  }
  climate_module_update_palette(palette);

  if (!MODULE_PALETTE_LOADED(s_climate_palette)) {
    return;
  }

  bool is_temperature_available =
      format_temperature(s_temperature_buffer, MAX_TEMPERATURE_STR_LEN, temp_unit);

  // Use formatting output to determine the color of text displayed
  GColor text_color =
      is_temperature_available ? s_climate_palette.normal : s_climate_palette.outofrange;

  substratum_renderer_update_text_layers(
      s_temperature_layers,
      OVERLAPPING_TEXT_LAYER_COUNT,
      s_temperature_buffer,
      text_color);

  // Weather is available if there is a temperature and condition is known
  s_climate_is_available =
      is_temperature_available && (s_weather_condition != CLIMATE_CONDITION_OUTOFRANGE);

  if (s_climate_icon_layer) {
    layer_mark_dirty(s_climate_icon_layer);
  }
}

bool climate_module_get_is_day() { return s_is_day; }
