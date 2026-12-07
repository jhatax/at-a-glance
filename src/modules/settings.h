#pragma once

#include <pebble.h>

#include "helper_computations.h"
#include "layout_style.h"

enum {
  TEMP_UNIT_F = 0,
  TEMP_UNIT_C,
  TEMP_UNIT_MIN = TEMP_UNIT_F,
  TEMP_UNIT_MAX = TEMP_UNIT_C,
  TEMP_UNIT_DEFAULT = TEMP_UNIT_F,
};

enum {
  BATTERY_ORIENTATION_HORIZONTAL = 0,
  BATTERY_ORIENTATION_VERTICAL,
  BATTERY_ORIENTATION_MIN = BATTERY_ORIENTATION_HORIZONTAL,
  BATTERY_ORIENTATION_MAX = BATTERY_ORIENTATION_VERTICAL,
  BATTERY_ORIENTATION_DEFAULT =
      PBL_IF_RECT_ELSE(BATTERY_ORIENTATION_HORIZONTAL, BATTERY_ORIENTATION_VERTICAL),
};

enum {
  STEPS_GOAL_MIN = 4000,
  STEPS_GOAL_DEFAULT = 10000,
  STEPS_GOAL_MAX = 32000,
};

#define TEMP_UNIT_VALID(value) (HELPER_VALUE_IN_RANGE((value), TEMP_UNIT_MIN, TEMP_UNIT_MAX))
#define DISPLAY_MODE_VALID(value) \
  (HELPER_VALUE_IN_RANGE((value), DISPLAY_MODE_MIN, DISPLAY_MODE_MAX))
#define BATTERY_ORIENTATION_VALID(value) \
  (HELPER_VALUE_IN_RANGE((value), BATTERY_ORIENTATION_MIN, BATTERY_ORIENTATION_MAX))
#define STEPS_GOAL_VALID(value) (HELPER_VALUE_IN_RANGE((value), STEPS_GOAL_MIN, STEPS_GOAL_MAX))

typedef struct {
  // Add new fields to persist at the bottom
  // We saved the temp_unit but don't persist it => we honor user's setting
  // received from PKJS (set in the companion app).
  uint8_t temp_unit;
  SupportedDisplayModes display_mode;
#ifdef PBL_HEALTH
  uint16_t steps_goal;
#endif
  uint8_t battery_orientation;
} WatchfaceSettings;

void settings_load(WatchfaceSettings* settings);
bool settings_save(const WatchfaceSettings* settings);
bool settings_set_display_mode(
    WatchfaceSettings* settings,
    int display_mode);
bool settings_set_temp_unit(
    WatchfaceSettings* settings,
    int temp_unit);
bool settings_set_battery_orientation(
    WatchfaceSettings* settings,
    int orientation);
#ifdef PBL_HEALTH
bool settings_set_steps_goal(
    WatchfaceSettings* settings,
    int goal);
#endif
