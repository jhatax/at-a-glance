#include "settings.h"

// The ID / key that specifies where settings are persisted in storage
// Need to be declared in ascending-order
// Pebble makes no guarantees about persistence, so we make a best effort
// to build settings from the WF and Clay.
enum {
  SETTINGS_OG = 2,
  SETTINGS_1_8,
  SETTINGS_PREV = SETTINGS_1_8,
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
  struct Settings_OG {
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
  struct Settings_OG legacy = {0};
  const size_t to_read = sizeof(legacy);

  if ((to_read == persist_get_size(key)) && (to_read == persist_read_data(key, &legacy, to_read))) {
    const size_t cached = (size_t)legacy.theme;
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
  return false;
}

static bool read_18_key(
    WatchfaceSettings* settings) {
  if (!settings) return false;
  const uint8_t key = SETTINGS_1_8;

  if (!persist_exists(key)) return false;

  // Get the 1_8 settings shape:
  // + hr_sample_minutes, weather_update_minutes
  struct Settings_1_8 {
    uint8_t temp_unit;
    SupportedTheme theme;
    uint8_t weather_update_minutes;
#ifdef PBL_HEALTH
    uint8_t hr_sample_minutes;
    uint16_t steps_goal;
#endif
    uint8_t battery_orientation;
  };
  struct Settings_1_8 legacy = {0};
  const size_t to_read = sizeof(legacy);

  if ((to_read == persist_get_size(key)) && (to_read == persist_read_data(key, &legacy, to_read))) {
    const size_t cached = (size_t)legacy.theme;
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
  return false;
}

static bool read_legacy_keys(
    WatchfaceSettings* settings) {
  if (!settings) return false;

  for (int key = SETTINGS_PREV; key >= SETTINGS_OG; --key) {
    switch (key) {
      case SETTINGS_1_8:
        if (read_18_key(settings))
          return true;
        else
          continue;
      case SETTINGS_OG:
        if (read_og_key(settings))
          return true;
        else
          continue;
      default:
        break;
    }
  }
  return false;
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

/*
 * Settings load state after sanitization and any requested write.
 * `write result` is true when the full key 4 record was written.
 * `try_legacy_cleanup` permits a best-effort delete of any remaining legacy keys.
 *
 * | Case                  | defaults | persist | clean | Outcome |
 * | --------------------- | -------- | ------- | ----- | ------- |
 * | A. No saved record    | true     | false   | false | Defaults in-memory |
 * | B. #4 read & valid    | false    | false   | true  | Load; cleanup |
 * | C. #4 read, sanitized | false    | true    | true  | Sanitzed; persist; cleanup |
 * | D. #4 read-err        | true     | false   | false | Defaults; no deletions |
 * | E. #4 key-err & #old  | false    | true    | (#4-save) => true | del #4; save newest; clean |
 * | F. #4 key-err & solo  | true     | false   | false | del #4; defaults in-memory. |
 * | G. #old, no #4        | false    | true    | (#4-save) => true | save newest; clean |
 * | H. CLEAN SLATE.       | true     | false   | false | Use defaults |
 */
void settings_load(
    WatchfaceSettings* settings) {
  if (!settings) {
    return;
  }

  int32_t to_read = 0;
  uint8_t key = SETTINGS_CURR;

  // Start with defaults in memory and no storage changes requested.
  bool apply_defaults = true;
  bool to_persist = false;
  bool try_legacy_cleanup = false;

  // Find a key that exists
  for (; key >= SETTINGS_OG; --key) {
    if (persist_exists(key)) {
      to_read = persist_get_size(key);
      if (to_read >= 0)
        break;
      else
        to_read = 0;
    }
  }

  // Some data exists to be read -> otherwise no change to state
  if (to_read > 0) {
    // A wrong-sized key 4 can redirect the loop to the legacy lookup once.
    do {
      // Last statement of do has to be a break to end the loop;
      switch (key) {
        case SETTINGS_CURR:
          if (to_read == sizeof(PersistedSettings)) {
            PersistedSettings saved = {0};
            // A short read or error leaves the initial flags in place.
            if (to_read == persist_read_data(key, &saved, to_read)) {
              // The RIGHT number of bytes were read
              settings->battery_orientation = saved.battery_orientation;
              settings->theme = saved.theme;
#ifdef PBL_HEALTH
              settings->steps_goal = saved.steps_goal;
#endif
              apply_defaults = false;
              try_legacy_cleanup = true;
            }
            break;
          } else {
            // Wrong size of the current settings object was persisted.
            // There should be a state change now:
            // 1. settings should be deleted:
            persist_delete(key);

            // state variables are the same as their default values
            // 2. Check if there are any legacy keys to read
            // -> Handler will set state appropriately
            --key;
            continue;
          }
        case SETTINGS_1_8:
        case SETTINGS_OG:
          // change state *only* if a legacy key was read
          // Defaults: NO, Persist: YES
          if (read_legacy_keys(settings)) {
            to_persist = true;
            apply_defaults = false;
          }
          break;
        default:
          // Reset to initialization values
          apply_defaults = true;
          to_persist = false;
          break;
      }
      break;
    } while (true);
  }
  // Flow:
  // CHANGE STATE variables IFFf the result of an operation warrants state change.
  // DO NOT assign the return value of an operation to a STATE variable.
  // 1. Check if defaults need to be applied.
  // 2. Sanitize `loaded` settings
  // 3. Persist if needed
  // 4. Cleanup legacy is needed

  // 1.
  if (apply_defaults) settings_apply_defaults(settings);

  // 2.
  if (settings_sanitize(settings)) to_persist = true;

  // Attempt a requested write even when a full read already permits cleanup.
  try_legacy_cleanup |= (to_persist && settings_save(settings));

  // 4.
  if (try_legacy_cleanup) {
    // Delete all legacy keys
    for (uint8_t key = SETTINGS_PREV; key >= SETTINGS_OG; --key) {
      if (persist_exists(key)) {
        persist_delete(key);
      }
    }
  }
}

// It is critical that you are deliberately frugal with writing to persisted storage.
// This is on the watchface and Pebble has specific documentation about persistent writes.
// Pebble provides no guarantee that identical data is internally deduplicated.
// Pebble provides no guarantee that data will be read back or written as requested.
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
