#pragma once

#include <pebble.h>

// Additional SDK declarations needed to compile the watchface in the climate fixture.
#ifdef PBL_HEALTH
#define PBL_IF_HEALTH_ELSE(health_value, no_health_value) (health_value)
#else
#define PBL_IF_HEALTH_ELSE(health_value, no_health_value) (no_health_value)
#endif

Layer* window_get_root_layer(const Window* window);
void window_set_background_color(
    Window* window,
    GColor color);
