#pragma once

#include "watchface.h"
#include "watchface_components.h"

bool watchface_chrome_create_location(
    Layer* root,
    const WatchfaceTextSubstratum* location,
    GFont location_font);
void watchface_chrome_update_location(const LocationUpdate* location);
void watchface_chrome_refresh_location(const ColorPalette* palette);

bool watchface_chrome_create_horiz_rule(
    Layer* root,
    const WatchfaceFrame* frame);
void watchface_chrome_refresh_horiz_rule(
    const ColorPalette* palette,
    bool is_battery_vertical);

bool watchface_chrome_create_bt(
    Layer* root,
    const WatchfaceFrame* frame);
void watchface_chrome_update_bt_connection(void);
void watchface_chrome_refresh_bt(
    const ColorPalette* palette,
    const WatchfaceFrame* frame);

void watchface_chrome_destroy(void);
