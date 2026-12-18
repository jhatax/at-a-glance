#include "date.h"

#include "substratum_renderer.h"

#define MAX_STR_LEN 18
static char s_date_buffer[MAX_STR_LEN] = {0};
static TextLayer* s_date_layers[OVERLAPPING_TEXT_LAYER_COUNT];

bool date_module_create(
    Layer* root,
    const WatchfaceTextSubstratum* text,
    GFont font) {
  if (!root || !text || !font) {
    return false;
  }

  if (!substratum_renderer_create_text_layers(
          root,
          text,
          s_date_layers,
          OVERLAPPING_TEXT_LAYER_COUNT,
          font)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create date text layers");
    return false;
  }

  return true;
}

void date_module_destroy() {
  for (uint8_t i = 0; i < OVERLAPPING_TEXT_LAYER_COUNT; ++i) {
    text_layer_destroy(s_date_layers[i]);
  }
  memset(s_date_layers, 0, sizeof(s_date_layers));

  s_date_buffer[0] = '\0';
}

static const char* const c_weekdays[] = {
    "Sun",
    "Mon",
    "Tue",
    "Wed",
    "Thu",
    "Fri",
    "Sat",
};
static const char* const c_months[] = {
    "JAN",
    "FEB",
    "MAR",
    "APR",
    "MAY",
    "JUN",
    "JUL",
    "AUG",
    "SEP",
    "OCT",
    "NOV",
    "DEC",
};

void date_module_update(
    const struct tm* local_time) {
  if (!local_time) {
    return;
  }

  snprintf(
      s_date_buffer,
      MAX_STR_LEN,
      "%s %d %s",
      c_weekdays[local_time->tm_wday],
      local_time->tm_mday,
      c_months[local_time->tm_mon]);
}

void date_module_refresh(
    const ColorPalette* palette) {
  if (!palette) {
    return;
  }

  substratum_renderer_update_text_layers(
      s_date_layers,
      OVERLAPPING_TEXT_LAYER_COUNT,
      s_date_buffer,
      substratum_renderer_color_for_role(palette, WATCHFACE_COLOR_ROLE_DATE));
}
