#pragma once
#include <pebble.h>

#include "helper_computations.h"
#include "layout_style.h"

typedef uint8_t TemperatureUnit, BatteryOrientation, FontsPreference, ScheduleType;

static const TemperatureUnit TEMP_UNIT_F = 0;
static const TemperatureUnit TEMP_UNIT_C = 1;
static const TemperatureUnit TEMP_UNIT_DEFAULT = TEMP_UNIT_F;

static const BatteryOrientation BATTERY_ORIENTATION_HORIZONTAL = 0;
static const BatteryOrientation BATTERY_ORIENTATION_VERT_RIGHT = 1;
static const BatteryOrientation BATTERY_ORIENTATION_DEFAULT =
    PBL_IF_RECT_ELSE(BATTERY_ORIENTATION_HORIZONTAL, BATTERY_ORIENTATION_VERT_RIGHT);

static const int16_t STEPS_INVALID = -1;
static const int16_t STEPS_GOAL_MIN = 1;
static const int16_t STEPS_GOAL_DEFAULT = 10000;
static const int16_t STEPS_GOAL_MAX = 32000;

/*
static const ScheduleType SCHED_DIURNAL = 0;
static const ScheduleType SCHED_PEBBLE = 1;
static const ScheduleType SCHED_DEFAULT = SCHED_DIURNAL;

static const FontsPreference FONTS_CUSTOM = 0;
static const FontsPreference FONTS_SYSTEM = 1;
static const FontsPreference FONTS_DEFAULT = FONTS_CUSTOM;
 */

#define TEMP_UNIT_VALID(value) (HELPER_VALUE_IN_RANGE((value), TEMP_UNIT_F, TEMP_UNIT_C))
#define BATTERY_ORIENTATION_VALID(value) \
  (HELPER_VALUE_IN_RANGE((value), BATTERY_ORIENTATION_HORIZONTAL, BATTERY_ORIENTATION_VERT_RIGHT))
#define STEPS_GOAL_VALID(value) (HELPER_VALUE_IN_RANGE((value), STEPS_GOAL_MIN, STEPS_GOAL_MAX))

typedef struct {
  // Add new fields to persist at the bottom
  // We saved the temp_unit but don't persist it => we honor user's setting
  // received from PKJS (set in the companion app).
  TemperatureUnit temp_unit;
  SupportedTheme theme;
#ifdef PBL_HEALTH
  uint16_t steps_goal;
#endif
  BatteryOrientation battery_orientation;
  bool emulate_mono;
  FontsPreference typography;
  ScheduleType schedule_type;
} WatchfaceSettings;

// Version 4 Persisted keys:
// 1. Display Mode
// 2. Battery Orientation
// 3. If Health, Steps_Goal
typedef struct {
  SupportedTheme theme;
  BatteryOrientation battery_orientation;
#ifdef PBL_HEALTH
  uint16_t steps_goal;
#endif
  bool emulate_mono;
  FontsPreference fonts;
  ScheduleType schedule_type;
} PersistedSettings;

void settings_load(WatchfaceSettings* settings);
bool settings_save(const WatchfaceSettings* settings);
bool settings_set_theme(
    WatchfaceSettings* settings,
    int theme);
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
