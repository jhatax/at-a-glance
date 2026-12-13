#include "settings.h"

// The ID / key that specifies where settings are persisted in storage
// Need to be declared in ascending-order
enum {
  SETTINGS_OG = 2,
  SETTINGS_1_8,
  SETTINGS_CURR,
};

static const SupportedTheme c_legacy_to_new_theme_map[] = {
    THEME_B_ON_W,
    THEME_W_ON_B,
#ifdef PBL_COLOR
    THEME_CELESTE,
    THEME_OXFORD,
#endif
};

static const size_t c_legacy_themes_count = ARRAY_LENGTH(c_legacy_to_new_theme_map);

// Version 4 Persisted keys:
// 1. Display Mode
// 2. Battery Orientation
// 3. If Health, Steps_Goal
typedef struct AAGSettingsToPersist {
  SupportedTheme theme;
  uint8_t battery_orientation;
#ifdef PBL_HEALTH
  uint16_t steps_goal;
#endif
} PersistedSettings;

static void settings_apply_defaults(
    WatchfaceSettings* settings) {
  if (!settings) {
    return;
  }

  *settings = (WatchfaceSettings){
      .temp_unit = TEMP_UNIT_DEFAULT,
      .theme = THEME_DEFAULT,
      .battery_orientation = BATTERY_ORIENTATION_DEFAULT,
#ifdef PBL_HEALTH
      .steps_goal = STEPS_GOAL_DEFAULT,
#endif
  };
}

static bool settings_sanitize(
    WatchfaceSettings* settings) {
  if (!settings) {
    // Nothing to change
    return false;
  }
  bool changed = false;
  // Temperature Unit is not persisted; it is received every init and subsequent
  // change from PKJS (when user updates their preference, for example).
  if (!TEMP_UNIT_VALID(settings->temp_unit)) {
    settings->temp_unit = TEMP_UNIT_DEFAULT;
  }
#ifdef PBL_HEALTH
  if (!STEPS_GOAL_VALID(settings->steps_goal)) {
    settings->steps_goal = STEPS_GOAL_DEFAULT;
    changed = true;
  }
#endif
  if (!is_theme_valid(settings->theme)) {
    settings->theme = THEME_DEFAULT;
    changed = true;
  }
  if (!BATTERY_ORIENTATION_VALID(settings->battery_orientation)) {
    settings->battery_orientation = BATTERY_ORIENTATION_DEFAULT;
    changed = true;
  }
  return changed;
}

static bool read_og_key(
    WatchfaceSettings* settings) {
  if (!settings) return false;

  const uint8_t key = SETTINGS_OG;
  if (!persist_exists(key)) return false;

  // Get the original settings shape:
  // + time_format, hr_sample_minutes, weather_update_minutes
  struct LegacySettings {
    uint8_t temp_unit;
    uint8_t time_format;
    SupportedTheme theme;
    uint8_t weather_update_minutes;
#ifdef PBL_HEALTH
    uint8_t hr_sample_minutes;
    uint16_t steps_goal;
#endif
    uint8_t battery_orientation;
  };
  struct LegacySettings legacy = {0};
  const uint16_t to_read = sizeof(legacy);
  int32_t bytes_read = persist_read_data(key, &legacy, to_read);
  if (bytes_read != to_read) {
    APP_LOG(
        APP_LOG_LEVEL_WARNING,
        "Persisted settings read failed: result=%d expected=%d",
        bytes_read,
        to_read);
    if (bytes_read > 0) {
      // Indicates an incomplete write in the earlier step
      persist_delete(key);
    }
    return false;
  } else {
    size_t cached = (size_t)legacy.theme;
    *settings = (WatchfaceSettings){
        .theme = HELPER_IF_ELSE(
            (cached < c_legacy_themes_count),
            c_legacy_to_new_theme_map[cached],
            THEME_DEFAULT),
        .battery_orientation = legacy.battery_orientation,
#ifdef PBL_HEALTH
        .steps_goal = legacy.steps_goal,
#endif
    };
    return true;
  }
}

static bool read_18_key(
    WatchfaceSettings* settings) {
  if (!settings) return false;
  const uint8_t key = SETTINGS_1_8;

  if (!persist_exists(key)) return false;

  // Get the 1_8 settings shape:
  // + hr_sample_minutes, weather_update_minutes
  struct LegacySettings {
    uint8_t temp_unit;
    SupportedTheme theme;
    uint8_t weather_update_minutes;
#ifdef PBL_HEALTH
    uint8_t hr_sample_minutes;
    uint16_t steps_goal;
#endif
    uint8_t battery_orientation;
  };
  struct LegacySettings legacy = {0};
  const uint16_t to_read = sizeof(legacy);
  int32_t bytes_read = persist_read_data(key, &legacy, to_read);
  if (bytes_read != to_read) {
    APP_LOG(
        APP_LOG_LEVEL_WARNING,
        "Persisted settings read failed: result=%d expected=%d",
        bytes_read,
        to_read);
    if (bytes_read > 0) {
      // Indicates an incomplete write in the earlier step
      persist_delete(key);
    }
    return false;
  } else {
    size_t cached = (size_t)legacy.theme;
    *settings = (WatchfaceSettings){
        .theme = HELPER_IF_ELSE(
            (cached < c_legacy_themes_count),
            c_legacy_to_new_theme_map[cached],
            THEME_DEFAULT),
        .battery_orientation = legacy.battery_orientation,
#ifdef PBL_HEALTH
        .steps_goal = legacy.steps_goal,
#endif
    };
    return true;
  }
}

static bool read_legacy_key(
    const uint8_t key,
    WatchfaceSettings* settings) {
  if (!settings) return false;

  switch (key) {
    case SETTINGS_1_8:
      return read_18_key(settings);
    case SETTINGS_OG:
      return read_og_key(settings);
    default:
      return false;
  }
}

static void delete_keys_descending_order(
    uint8_t key_start) {
  for (uint8_t key = key_start; key >= SETTINGS_OG; --key) {
    if (persist_exists(key)) {
      persist_delete(key);
    }
  }
}

// This "API" block is called by other modules or main
bool settings_set_theme(
    WatchfaceSettings* settings,
    int theme) {
  if (!settings || !is_theme_valid(theme)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Settings rejected Theme: value=%d", theme);
    return false;
  }

  settings->theme = (SupportedTheme)theme;
  return true;
}

bool settings_set_temp_unit(
    WatchfaceSettings* settings,
    int temp_unit) {
  if (!settings || !TEMP_UNIT_VALID(temp_unit)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Settings rejected TEMP_UNIT: value=%d", temp_unit);
    return false;
  }

  settings->temp_unit = (uint8_t)temp_unit;
  return true;
}

bool settings_set_battery_orientation(
    WatchfaceSettings* settings,
    int orientation) {
  if (!settings || !BATTERY_ORIENTATION_VALID(orientation)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Settings rejected BATTERY_ORIENTATION: value=%d", orientation);
    return false;
  }

  settings->battery_orientation = (uint8_t)orientation;
  return true;
}

#ifdef PBL_HEALTH
bool settings_set_steps_goal(
    WatchfaceSettings* settings,
    int goal) {
  if (!settings || !STEPS_GOAL_VALID(goal)) {
    return false;
  }

  settings->steps_goal = (uint16_t)goal;
  return true;
}
#endif

void settings_load(
    WatchfaceSettings* settings) {
  if (!settings) {
    return;
  }

  int32_t to_read = 0;
  uint8_t key = SETTINGS_CURR;
  int32_t bytes_read = 0;
  bool should_persist = false;
  bool reset = false;

  for (; key >= SETTINGS_OG; --key) {
    if (persist_exists(key)) {
      to_read = persist_get_size(key);
      if (to_read >= 0)
        break;
      else
        to_read = 0;
    }
  }

  // Some data exists to be read
  if (to_read > 0) {
    if (key == SETTINGS_CURR) {
      if (to_read == sizeof(PersistedSettings)) {
        PersistedSettings saved = {0};
        bytes_read = persist_read_data(key, &saved, to_read);
        if (bytes_read != to_read) {
          APP_LOG(
              APP_LOG_LEVEL_WARNING,
              "Persisted settings read failed: result=%d expected=%d",
              bytes_read,
              to_read);
          // The write number of bytes exist to be read; there was just a read-error
          // It has been logged; start the watch with reset / sanitized settings this time
          // Don't persist anything because settings might be good.
          reset = true;
        } else {
          settings->battery_orientation = saved.battery_orientation;
          settings->theme = saved.theme;
#ifdef PBL_HEALTH
          settings->steps_goal = saved.steps_goal;
#endif
        }
      } else {
        // Wrong size of the current settings object to read
        // Therefore, settings should be deleted and persisted anew
        persist_delete(key);
        reset = should_persist = true;
      }
    } else {
      // There is a legacy key for which a size was read
      if (read_legacy_key(key, settings)) {
        should_persist = true;
      } else {
        // Couldn't read the legacy key either, reset settings
        reset = true;
      }
    }
  } else {
    // Nothing has been persisted as no text exists to be read
    reset = true;
  }

  if (reset) settings_apply_defaults(settings);
  if (settings_sanitize(settings)) should_persist = true;
  bool did_persist = false;
  if (should_persist) {
    did_persist = settings_save(settings);
  }
  if (SETTINGS_CURR == key || did_persist) {
    // Delete all legacy keys
    delete_keys_descending_order(SETTINGS_1_8);
  }
}

// It is critical that you are deliberately frugal with writing to persisted storage
// This is on the watchface and Pebble has specific documentation about persistent writes.
// Pebble provides no guarantee that identical data is internally deduplicated.
bool settings_save(
    const WatchfaceSettings* settings) {
  if (!settings) {
    return false;
  }
  PersistedSettings toPersist = (PersistedSettings){
      .theme = settings->theme,
      .battery_orientation = settings->battery_orientation,
#ifdef PBL_HEALTH
      .steps_goal = settings->steps_goal,
#endif
  };
  const uint16_t expected_size = sizeof(toPersist);
  int32_t bytes_written = persist_write_data(SETTINGS_CURR, &toPersist, expected_size);
  if (bytes_written != expected_size) {
    APP_LOG(
        APP_LOG_LEVEL_WARNING,
        "Persisted settings write failed: result=%d expected=%d",
        bytes_written,
        expected_size);
    if (bytes_written > 0) persist_delete(SETTINGS_CURR);
    return false;
  }

  return true;
}
// End "API" block
