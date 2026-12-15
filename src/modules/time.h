#pragma once

#include <pebble.h>

#include "watchface_components.h"

bool time_module_create(
    Layer* root,
    const WatchfaceTextSubstratum* text,
    GFont font);
void time_module_destroy();
void time_module_update(
    const struct tm* local_time,
    bool is_24h);
void time_module_refresh(const ColorPalette* palette);
