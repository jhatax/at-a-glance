#pragma once

#include <pebble.h>

#include "watchface.h"
#include "watchface_components.h"

bool climate_module_create(
    Layer* root,
    const WatchfaceTextSubstratum* text,
    const WatchfaceFrame* condition,
    GFont text_font);
void climate_module_destroy();

void climate_module_update_climate(const ClimateUpdate* update);

void climate_module_refresh_climate(
    const ColorPalette* palette,
    uint8_t temp_unit);

bool climate_module_get_is_day();
