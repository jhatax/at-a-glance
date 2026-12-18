#include "time.h"

#include "settings.h"
#include "substratum_renderer.h"

#define MAX_STR_LEN 8
static char s_time_buffer[MAX_STR_LEN] = {0};
static TextLayer* s_time_layers[OVERLAPPING_TEXT_LAYER_COUNT];

bool time_module_create(
    Layer* root,
    const WatchfaceTextSubstratum* text,
    GFont font) {
  if (!root || !text || !font) {
    return false;
  }

  if (!substratum_renderer_create_text_layers(
          root,
          text,
          s_time_layers,
          ARRAY_LENGTH(s_time_layers),
          font)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create time text layer");
    return false;
  }

  return true;
}

void time_module_destroy() {
  for (uint8_t i = 0; i < ARRAY_LENGTH(s_time_layers); ++i) {
    text_layer_destroy(s_time_layers[i]);
  }
  memset(s_time_layers, 0, sizeof(s_time_layers));

  s_time_buffer[0] = '\0';
}

void time_module_update(
    const struct tm* local_time,
    bool is_24h) {
  if (!local_time) {
    return;
  }

  strftime(s_time_buffer, sizeof(s_time_buffer), is_24h ? "%H:%M" : "%I:%M", local_time);
  if (!is_24h && s_time_buffer[0] == '0') {
    memmove(s_time_buffer, s_time_buffer + 1, strlen(s_time_buffer));
  }
}

void time_module_refresh(
    const ColorPalette* palette) {
  if (!palette) {
    return;
  }

  substratum_renderer_update_text_layers(
      s_time_layers,
      ARRAY_LENGTH(s_time_layers),
      s_time_buffer,
      substratum_renderer_color_for_role(palette, WATCHFACE_COLOR_ROLE_TIME));
}
