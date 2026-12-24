#pragma once

#include <pebble.h>

#include "helper.h"

#if (defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO))
#define IS_LARGE_DISPLAY 1
#else
#define IS_LARGE_DISPLAY 0
#endif

#define FULL_OR_COMPACT(a, b) ((IS_LARGE_DISPLAY) ? (a) : (b))

// Reference design icon dimensions
static const int16_t WATCHFACE_ICON_DIMS = 28;
static const int16_t WATCHFACE_ICON_CENTER = ((WATCHFACE_ICON_DIMS >> 1) - 1);

// Layout placement based on full or compact characterization
static const int16_t BATTERY_TRACK_MINDIM = 6;
static const int16_t X_MARGIN = BATTERY_TRACK_MINDIM;
static const int16_t Y_MARGIN = PBL_IF_ROUND_ELSE(7, 4);
static const int16_t TIME_Y = HELPER_SCALE_ROUND(18, PBL_DISPLAY_HEIGHT, 100);
#if defined(PBL_PLATFORM_GABBRO)
static const int16_t TIME_TEXT_HEIGHT = 72;
#else
static const int16_t TIME_TEXT_HEIGHT = FULL_OR_COMPACT(64, 44);
#endif
static const int16_t HORIZ_RULE_WIDTH = HELPER_SCALE_ROUND(56, PBL_DISPLAY_WIDTH, 100);
static const int16_t HORIZ_RULE_X = HELPER_ROUND_UP((PBL_DISPLAY_WIDTH - HORIZ_RULE_WIDTH), 2);
static const int16_t BATTERY_BAND_HEIGHT = 16;
static const int16_t HORIZ_TRACK_HEIGHT = 3;
static const int16_t BATTERY_TRACK_MAXDIM_PERCENT = 64;
static const int16_t BATTERY_TRACK_MAXDIM = HELPER_SCALE_ROUND(
    (int16_t)HELPER_MIN(PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT),
    BATTERY_TRACK_MAXDIM_PERCENT,
    100);
static const int16_t BATTERY_FILL_INSET = 1;
static const int16_t BATT_BAND_ICON_DIMS = BATTERY_BAND_HEIGHT;
static const int16_t CLIMATE_WIDTH_PERCENT = 27;
static const int16_t GAP = 2;
static const int16_t ICON_DIMS = FULL_OR_COMPACT(28, 18);
static const int16_t TEXT_HEIGHT = FULL_OR_COMPACT(22, 18);
#ifdef PBL_HEALTH
static const int16_t HEALTH_TEXT_WIDTH = FULL_OR_COMPACT(56, 42);
#endif
