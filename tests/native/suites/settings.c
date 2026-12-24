#include "modules/settings.h"

#include <limits.h>
#include <string.h>

#include "test_mocks.h"
#include "test_runner.h"

// Suite: settings defaults, persistence migration, validation, and setters.
enum { LEGACY_KEY = 2, LEGACY_1_8_KEY = 3, CURRENT_KEY = 4 };

// Frozen little-endian Pebble records: Celsius, dark theme, 60-minute weather,
// vertical battery; health records also contain 30-minute HR and 20,000 steps.
// Key 2 contains the removed 24-hour time-format byte after temp_unit.
#ifdef PBL_HEALTH
static const uint8_t legacy_record[] = {1, 0, 1, 60, 30, 0, 0x20, 0x4e, 1, 0};
static const uint8_t legacy_1_8_record[] = {1, 1, 60, 30, 0x20, 0x4e, 1, 0};
#else
static const uint8_t legacy_record[] = {1, 0, 1, 60, 1};
static const uint8_t legacy_1_8_record[] = {1, 1, 60, 1};
#endif

static const struct {
  uint32_t key;
  const uint8_t* record;
  size_t size;
} legacy_cases[] = {
    {LEGACY_KEY, legacy_record, sizeof(legacy_record)},
    {LEGACY_1_8_KEY, legacy_1_8_record, sizeof(legacy_1_8_record)},
};

_Static_assert(
    sizeof(SupportedTheme) == 1,
    "Match Pebble enum storage");

// Clar lifecycle: none; cases reset their dependencies before use.
// Suite helpers: called explicitly by test cases.
static WatchfaceSettings saved_settings(
    void) {
  return (WatchfaceSettings){
      .temp_unit = TEMP_UNIT_C,
      .theme = THEME_W_ON_B,
      .battery_orientation = BATTERY_ORIENTATION_VERT_RIGHT,
#ifdef PBL_HEALTH
      .steps_goal = 20000,
#endif
  };
}

static int seed_current_record(
    const WatchfaceSettings* settings) {
  cl_assert(settings_save(settings));
  test_storage_write_calls = 0;
  int size = persist_get_size(CURRENT_KEY);
  cl_assert(size == sizeof(PersistedSettings));
  return size;
}

static void check_saved_values(
    const WatchfaceSettings* settings) {
  cl_assert_equal_i(TEMP_UNIT_DEFAULT, settings->temp_unit);
  cl_assert_equal_i(THEME_W_ON_B, settings->theme);
  cl_assert_equal_i(BATTERY_ORIENTATION_VERT_RIGHT, settings->battery_orientation);
#ifdef PBL_HEALTH
  cl_assert_equal_i(20000, settings->steps_goal);
#endif
}

static void check_defaults(
    const WatchfaceSettings* settings) {
  cl_assert_equal_i(TEMP_UNIT_DEFAULT, settings->temp_unit);
  cl_assert_equal_i(THEME_DEFAULT, settings->theme);
  cl_assert_equal_i(BATTERY_ORIENTATION_DEFAULT, settings->battery_orientation);
#ifdef PBL_HEALTH
  cl_assert_equal_i(STEPS_GOAL_DEFAULT, settings->steps_goal);
#endif
}

// Test cases.
void test_settings__defaults(
    void) {
  test_storage_reset();
  WatchfaceSettings settings;
  memset(&settings, 0xff, sizeof(settings));
  settings_load(&settings);
  check_defaults(&settings);
  cl_assert(!persist_exists(CURRENT_KEY));
  cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 0);
}

void test_settings__current_load(
    void) {
  test_storage_reset();
  WatchfaceSettings settings = saved_settings();
  seed_current_record(&settings);
  // Start with the runtime temperature default and force the saved fields to be loaded.
  memset(&settings, 0xff, sizeof(settings));
  settings.temp_unit = TEMP_UNIT_DEFAULT;
  settings_load(&settings);
  check_saved_values(&settings);
  cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 0);
}

void test_settings__legacy_migration(
    void) {
  for (size_t i = 0; i < ARRAY_LENGTH(legacy_cases); ++i) {
    test_context("legacy key=%u", (unsigned)legacy_cases[i].key);
    test_storage_reset();
    test_storage_seed(legacy_cases[i].key, legacy_cases[i].record, legacy_cases[i].size);
    WatchfaceSettings settings;
    settings_load(&settings);
    check_saved_values(&settings);
    cl_assert(!persist_exists(legacy_cases[i].key) && persist_exists(CURRENT_KEY));
    cl_assert_equal_i(1, test_storage_write_calls);
    // A second launch must use the new record without another migration write.
    memset(&settings, 0xff, sizeof(settings));
    settings.temp_unit = TEMP_UNIT_DEFAULT;
    settings_load(&settings);
    check_saved_values(&settings);
    cl_assert_equal_i(1, test_storage_write_calls);
  }
}

void test_settings__legacy_theme_bounds(
    void) {
  const SupportedTheme expected_themes[] = {
      THEME_B_ON_W,
      THEME_W_ON_B,
#ifdef PBL_COLOR
      THEME_CELESTE,
      THEME_OXFORD,
#endif
  };
  for (size_t i = 0; i < ARRAY_LENGTH(legacy_cases); ++i) {
    const uint32_t key = legacy_cases[i].key;
    // Key 2 stores an extra time-format byte before the theme.
    const size_t theme_offset = key == LEGACY_KEY ? 2 : 1;
    uint8_t record[sizeof(legacy_record)];
    memcpy(record, legacy_cases[i].record, legacy_cases[i].size);
    for (unsigned raw = 0; raw <= UINT8_MAX; ++raw) {
      test_context("legacy key=%u raw theme=%u", (unsigned)key, raw);
      test_storage_reset();
      record[theme_offset] = (uint8_t)raw;
      test_storage_seed(key, record, legacy_cases[i].size);

      WatchfaceSettings settings = {0};
      settings_load(&settings);
      SupportedTheme expected =
          raw < ARRAY_LENGTH(expected_themes) ? expected_themes[raw] : THEME_DEFAULT;
      cl_assert_equal_i(expected, settings.theme);
      cl_assert_equal_i(BATTERY_ORIENTATION_VERT_RIGHT, settings.battery_orientation);
    }
  }
}

void test_settings__current_takes_precedence(
    void) {
  test_storage_reset();
  test_storage_seed(LEGACY_KEY, legacy_record, sizeof(legacy_record));
  WatchfaceSettings settings = saved_settings();
  settings.theme = THEME_B_ON_W;
  seed_current_record(&settings);
  memset(&settings, 0xff, sizeof(settings));
  settings.temp_unit = TEMP_UNIT_DEFAULT;
  settings_load(&settings);
  cl_assert_equal_i(THEME_B_ON_W, settings.theme);
  cl_assert(persist_exists(CURRENT_KEY) && !persist_exists(LEGACY_KEY));
  cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 1);
}

void test_settings__legacy_read_failure(
    void) {
  const int failures[] = {-1, 1};
  for (size_t i = 0; i < ARRAY_LENGTH(legacy_cases); ++i) {
    uint32_t key = legacy_cases[i].key;
    for (size_t j = 0; j < ARRAY_LENGTH(failures); ++j) {
      test_context("legacy key=%u read result=%d", (unsigned)key, failures[j]);
      test_storage_reset();
      test_storage_seed(key, legacy_cases[i].record, legacy_cases[i].size);
      test_storage_read_result = failures[j];
      WatchfaceSettings settings;
      settings_load(&settings);
      check_defaults(&settings);
      cl_assert(persist_exists(key) && !persist_exists(CURRENT_KEY));
      cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 0);
    }
  }
}

void test_settings__legacy_read_failure_uses_older_record(
    void) {
  test_storage_reset();
  uint8_t newer_record[sizeof(legacy_1_8_record)];
  memcpy(newer_record, legacy_1_8_record, sizeof(newer_record));
  // Give key 3 a different theme so the test can identify which record was loaded.
  newer_record[1] = 0;
  test_storage_seed(LEGACY_1_8_KEY, newer_record, sizeof(newer_record));
  test_storage_seed(LEGACY_KEY, legacy_record, sizeof(legacy_record));
  test_storage_next_read_result = -1;

  WatchfaceSettings settings;
  settings_load(&settings);

  check_saved_values(&settings);
  cl_assert_equal_i(2, test_storage_read_calls);
  cl_assert(persist_exists(CURRENT_KEY));
  cl_assert(!persist_exists(LEGACY_1_8_KEY) && !persist_exists(LEGACY_KEY));
  cl_assert(test_storage_write_calls == 1 && test_storage_delete_calls == 2);
}

void test_settings__migration_write_failure(
    void) {
  const int failures[] = {-1, 1};
  for (size_t i = 0; i < ARRAY_LENGTH(legacy_cases); ++i) {
    uint32_t key = legacy_cases[i].key;
    const uint8_t* record = legacy_cases[i].record;
    size_t size = legacy_cases[i].size;
    for (size_t j = 0; j < ARRAY_LENGTH(failures); ++j) {
      test_context("legacy key=%u write result=%d", (unsigned)key, failures[j]);
      test_storage_reset();
      test_storage_seed(key, record, size);
      test_storage_write_result = failures[j];
      WatchfaceSettings settings;
      settings_load(&settings);
      check_saved_values(&settings);
      cl_assert(persist_exists(key) && !persist_exists(CURRENT_KEY));
      cl_assert_equal_i(size, persist_get_size(key));
      cl_assert(memcmp(test_storage_bytes(key), record, size) == 0);

      test_storage_write_result = NORMAL_IO;
      settings_load(&settings);
      check_saved_values(&settings);
      cl_assert(!persist_exists(key) && persist_exists(CURRENT_KEY));
    }
  }
}

void test_settings__current_read_failure(
    void) {
  const int failures[] = {-1, 1};
  for (size_t i = 0; i < ARRAY_LENGTH(failures); ++i) {
    test_context("current read result=%d", failures[i]);
    test_storage_reset();
    test_storage_seed(LEGACY_KEY, legacy_record, sizeof(legacy_record));
    test_storage_seed(LEGACY_1_8_KEY, legacy_1_8_record, sizeof(legacy_1_8_record));
    WatchfaceSettings settings = saved_settings();
    seed_current_record(&settings);
    test_storage_next_read_result = failures[i];
    settings_load(&settings);
    check_defaults(&settings);
    cl_assert(persist_exists(CURRENT_KEY));
    cl_assert(persist_exists(LEGACY_KEY) && persist_exists(LEGACY_1_8_KEY));
    cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 0);
    cl_assert_equal_i(1, test_storage_read_calls);

    memset(&settings, 0xff, sizeof(settings));
    settings.temp_unit = TEMP_UNIT_DEFAULT;
    settings_load(&settings);
    check_saved_values(&settings);
    cl_assert_equal_i(2, test_storage_read_calls);
    cl_assert(!persist_exists(LEGACY_KEY) && !persist_exists(LEGACY_1_8_KEY));
    cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 2);
  }
}

void test_settings__save_reload(
    void) {
  test_storage_reset();
  WatchfaceSettings settings = saved_settings();
  cl_assert(settings_save(&settings));
  cl_assert(persist_exists(CURRENT_KEY));
  memset(&settings, 0, sizeof(settings));
  settings_load(&settings);
  check_saved_values(&settings);
  cl_assert_equal_i(1, test_storage_write_calls);
}

void test_settings__invalid_stored_values(
    void) {
  test_storage_reset();
  WatchfaceSettings invalid;
  memset(&invalid, 0xff, sizeof(invalid));
  seed_current_record(&invalid);
  WatchfaceSettings settings = {.temp_unit = TEMP_UNIT_DEFAULT};
  settings_load(&settings);
  check_defaults(&settings);
  cl_assert(test_storage_write_calls == 1 && test_storage_delete_calls == 0);
  memset(&settings, 0xff, sizeof(settings));
  settings.temp_unit = TEMP_UNIT_DEFAULT;
  settings_load(&settings);
  check_defaults(&settings);
  cl_assert_equal_i(1, test_storage_write_calls);
}

void test_settings__invalid_record_size(
    void) {
  test_storage_reset();
  WatchfaceSettings settings = saved_settings();
  int valid_size = seed_current_record(&settings);
  const int sizes[] = {1, valid_size - 1, valid_size + 1};
  uint8_t record[valid_size + 1];
  memset(record, 0, sizeof(record));
  for (size_t i = 0; i < ARRAY_LENGTH(sizes); ++i) {
    test_context("sizes row=%zu", i);
    test_storage_reset();
    test_storage_seed(CURRENT_KEY, record, sizes[i]);
    settings_load(&settings);
    check_defaults(&settings);
    cl_assert(!persist_exists(CURRENT_KEY));
    cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 1);
  }
}

void test_settings__invalid_record_size_migrates_legacy(
    void) {
  const uint8_t malformed = 0;
  for (size_t i = 0; i < ARRAY_LENGTH(legacy_cases); ++i) {
    uint32_t key = legacy_cases[i].key;
    test_context("legacy key=%u", (unsigned)key);
    test_storage_reset();
    test_storage_seed(CURRENT_KEY, &malformed, sizeof(malformed));
    test_storage_seed(key, legacy_cases[i].record, legacy_cases[i].size);

    WatchfaceSettings settings;
    settings_load(&settings);

    check_saved_values(&settings);
    cl_assert(persist_exists(CURRENT_KEY) && !persist_exists(key));
    cl_assert(test_storage_write_calls == 1 && test_storage_delete_calls == 2);
  }
}

void test_settings__setter_boundaries(
    void) {
  test_storage_reset();
  WatchfaceSettings settings = saved_settings();
  const SupportedTheme themes[] = {
      THEME_B_ON_W,
      THEME_W_ON_B,
      THEME_MIXED_BW_WB,
#ifdef PBL_COLOR
      THEME_CELESTE,
      THEME_OXFORD,
      THEME_MIXED_BW_OX,
      THEME_MIXED_CEL_WB,
      THEME_MIXED_CEL_OX,
#endif
  };
  for (size_t i = 0; i < ARRAY_LENGTH(themes); ++i) {
    cl_assert(settings_set_theme(&settings, themes[i]));
    cl_assert_equal_i(themes[i], settings.theme);
  }
  for (int value = BATTERY_ORIENTATION_HORIZONTAL; value <= BATTERY_ORIENTATION_VERT_RIGHT;
       ++value) {
    cl_assert(settings_set_battery_orientation(&settings, value));
    cl_assert_equal_i(value, settings.battery_orientation);
  }
#ifdef PBL_HEALTH
  cl_assert(settings_set_steps_goal(&settings, 1));
  cl_assert_equal_i(1, settings.steps_goal);
  cl_assert(settings_set_steps_goal(&settings, 32000));
  cl_assert_equal_i(32000, settings.steps_goal);
#endif
  cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 0);
}

void test_settings__rejected_updates(
    void) {
  const struct {
    bool (*set)(
        WatchfaceSettings*,
        int);
    int invalid;
  } cases[] = {
      {settings_set_temp_unit, 2},
      {settings_set_theme, 7},
      {settings_set_theme, 3},
      {settings_set_battery_orientation, 2},
#ifdef PBL_HEALTH
      {settings_set_steps_goal, 0},
      {settings_set_steps_goal, 32001},
#endif
  };
  test_storage_reset();
  WatchfaceSettings settings = saved_settings();
  uint8_t before[sizeof(settings)];
  memcpy(before, &settings, sizeof(before));
  for (size_t i = 0; i < ARRAY_LENGTH(cases); ++i) {
    test_context("cases row=%zu", i);
    const int invalid[] = {cases[i].invalid, -1, INT_MIN, INT_MAX};
    for (size_t j = 0; j < ARRAY_LENGTH(invalid); ++j) {
      test_context("setter row=%zu invalid=%d", i, invalid[j]);
      cl_assert(!cases[i].set(&settings, invalid[j]));
      cl_assert(memcmp(&settings, before, sizeof(before)) == 0);
    }
    cl_assert(!cases[i].set(NULL, 0));
  }
  cl_assert(test_storage_write_calls == 0 && test_storage_delete_calls == 0);
}
