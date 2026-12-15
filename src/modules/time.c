#include "time.h"

#include "settings.h"
#include "substratum_renderer.h"

#define MAX_STR_LEN 8
static char s_time_buffer[MAX_STR_LEN] = {0};
static TextLayer* s_time_layer = NULL;

bool time_module_create(
    Layer* root,
    const WatchfaceTextSubstratum* text,
    GFont font) {
  if (!root || !text || !font) {
    return false;
  }

  s_time_layer = substratum_renderer_create_text_layer(root, text, font);
  if (!s_time_layer) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to create time text layer");
    return false;
  }

  return true;
}

void time_module_destroy() {
  if (s_time_layer) {
    text_layer_destroy(s_time_layer);
    s_time_layer = NULL;
  }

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
  if (!s_time_layer || !palette) {
    return;
  }

  substratum_renderer_update_text_layer(
      s_time_layer,
      s_time_buffer,
      substratum_renderer_color_for_role(palette, WATCHFACE_COLOR_ROLE_TIME));
}
