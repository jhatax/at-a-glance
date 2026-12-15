#pragma once

#include "watchface.h"
#include "watchface_components.h"

void watchface_chrome_set_palette(const ColorPalette* palette);

bool watchface_chrome_create_location(
    Layer* root,
    const WatchfaceTextSubstratum* location,
    GFont location_font);
void watchface_chrome_update_location(const LocationUpdate* location);
void watchface_chrome_refresh_location();

bool watchface_chrome_create_horiz_rule(
    Layer* root,
    const WatchfaceFrame* frame);
void watchface_chrome_refresh_horiz_rule(bool is_battery_vertical);

bool watchface_chrome_create_bt(
    Layer* root,
    const WatchfaceFrame* frame);
void watchface_chrome_update_bt_connection(bool connected);
void watchface_chrome_refresh_bt();

void watchface_chrome_destroy();
