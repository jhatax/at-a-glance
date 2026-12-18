#pragma once

#include <pebble.h>

#include "watchface_components.h"

// Architect
bool layout_watchface_prepare(
    WatchfaceSurface* surface,
    uint8_t battery_orientation);

void relayout_battery(WatchfaceSurface* surface);

// Stylist: Palette
void layout_watchface_update_palette(
    WatchfaceSurfaceStyle* style,
    SupportedTheme theme);

// Stylist: Fonts
bool layout_watchface_initialize_fonts(FontBook* fontbook);

bool layout_watchface_load_custom_fonts(FontBook* fontbook);

void layout_watchface_unload_custom_fonts(FontBook* fontbook);
