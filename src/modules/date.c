#include "date.h"

#include "substratum_renderer.h"

#define MAX_STR_LEN 18
static char s_date_buffer[MAX_STR_LEN] = {0};
static TextLayer* s_date_layer = NULL;

bool date_module_create(
    Layer* root,
    const WatchfaceTextSubstratum* text,
    GFont font) {
  if (!root || !text || !font) {
    return false;
  }

  s_date_layer = substratum_renderer_create_text_layer(root, text, font);
  if (!s_date_layer) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create date text layer");
    return false;
  }

  return true;
}

void date_module_destroy() {
  if (s_date_layer) {
    text_layer_destroy(s_date_layer);
    s_date_layer = NULL;
  }

  s_date_buffer[0] = '\0';
}

void date_module_update(
    const struct tm* local_time) {
  static const char* const c_weekdays[] = {
      "SUN",
      "MON",
      "TUE",
      "WED",
      "THU",
      "FRI",
      "SAT",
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

  if (!local_time) {
    return;
  }

  snprintf(
      s_date_buffer,
      MAX_STR_LEN,
      "%s·%d·%s",
      c_weekdays[local_time->tm_wday],
      local_time->tm_mday,
      c_months[local_time->tm_mon]);
}

void date_module_refresh(
    const ColorPalette* palette) {
  if (!s_date_layer || !palette) {
    return;
  }

  substratum_renderer_update_text_layer(
      s_date_layer,
      s_date_buffer,
      substratum_renderer_color_for_role(palette, WATCHFACE_COLOR_ROLE_DATE));
}
