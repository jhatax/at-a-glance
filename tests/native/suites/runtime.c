#include "test_mocks.h"
#include "test_runner.h"

// Suite: apply runtime inputs and select refresh, repaint, and relayout actions.
// Clar lifecycle: none; cases reset their dependencies before use.
// Suite helpers: called explicitly by test cases.
static WatchfaceSettings default_settings(
    void) {
  WatchfaceSettings settings = {
      .temp_unit = TEMP_UNIT_DEFAULT,
      .theme = THEME_DEFAULT,
      .battery_orientation = BATTERY_ORIENTATION_DEFAULT,
#ifdef PBL_HEALTH
      .steps_goal = STEPS_GOAL_DEFAULT,
#endif
  };
  return settings;
}

// Test cases.
void test_runtime__settings_dispatch(
    void) {
  const struct {
    WatchfaceDataMask field;
    u_int16_t updates;
  } cases[] = {
      {WATCHFACE_DATA_TEMP_UNIT, WF_SLOT_BIT(SLOT_TEMP_UNIT)},
      {WATCHFACE_DATA_BATTERY_ORIENTATION, WF_SLOT_BIT(SLOT_ORIENTATION)},
#ifdef PBL_HEALTH
      {WATCHFACE_DATA_STEPS_GOAL, WF_SLOT_BIT(SLOT_STEPS)},
#endif
  };
  for (size_t i = 0; i < ARRAY_LENGTH(cases); ++i) {
    test_context("cases row=%zu", i);
    test_watchface_reset();
    WatchfaceSettings settings = default_settings();
    WatchfaceEventData data = {
        .parsed = cases[i].field,
        .received = cases[i].field,
        .temp_unit = TEMP_UNIT_C,
        .battery_orientation = !BATTERY_ORIENTATION_DEFAULT,
        .steps_goal = 20000};
    watchface_apply_received_data(&data, &settings);
    cl_assert_equal_i(cases[i].field != WATCHFACE_DATA_TEMP_UNIT, data.settings_changed);
    cl_assert_equal_i(cases[i].updates, test_watchface.updates);
    cl_assert_equal_i(1, test_watchface.dispatches);
    if (cases[i].field == WATCHFACE_DATA_TEMP_UNIT)
      cl_assert_equal_i(TEMP_UNIT_C, settings.temp_unit);
    if (cases[i].field == WATCHFACE_DATA_BATTERY_ORIENTATION)
      cl_assert_equal_i(!BATTERY_ORIENTATION_DEFAULT, settings.battery_orientation);
#ifdef PBL_HEALTH
    if (cases[i].field == WATCHFACE_DATA_STEPS_GOAL) cl_assert_equal_i(20000, settings.steps_goal);
#endif
    // Repeating an acknowledged setting has no refresh or persistence trigger.
    test_watchface_reset();
    data.settings_changed = false;
    watchface_apply_received_data(&data, &settings);
    cl_assert(!data.settings_changed && test_watchface.updates == 0);
  }
}

void test_runtime__combined_repaint_dispatch(
    void) {
  test_watchface_reset();
  WatchfaceSettings settings = default_settings();
  WatchfaceEventData data = {
      .parsed = WATCHFACE_DATA_THEME | WATCHFACE_DATA_TEMP_UNIT | WATCHFACE_DATA_TIME_TICK |
                WATCHFACE_DATA_BATTERY_ORIENTATION,
      .theme = THEME_W_ON_B,
      .temp_unit = TEMP_UNIT_C,
      .battery_orientation = !BATTERY_ORIENTATION_DEFAULT};
  watchface_apply_received_data(&data, &settings);
  cl_assert(data.settings_changed && settings.theme == THEME_W_ON_B);
  cl_assert_equal_i(1, test_watchface.dispatches);
  cl_assert_equal_i(
      WF_SLOT_BIT(SLOT_REPAINT) | WF_SLOT_BIT(SLOT_TEMP_UNIT) | WF_SLOT_BIT(SLOT_TIME) |
          WF_SLOT_BIT(SLOT_ORIENTATION),
      test_watchface.updates);
  test_watchface_reset();
  data = (WatchfaceEventData){.parsed = WATCHFACE_DATA_THEME, .theme = THEME_W_ON_B};
  watchface_apply_received_data(&data, &settings);
  cl_assert(!data.settings_changed && test_watchface.updates == 0);
}

void test_runtime__rejected_settings(
    void) {
  WatchfaceDataMask mask =
      WATCHFACE_DATA_TEMP_UNIT | WATCHFACE_DATA_THEME | WATCHFACE_DATA_BATTERY_ORIENTATION;
#ifdef PBL_HEALTH
  mask |= WATCHFACE_DATA_STEPS_GOAL;
#endif
  for (int parsed = 0; parsed <= 1; ++parsed) {
    test_watchface_reset();
    WatchfaceSettings settings = default_settings();
    uint8_t before[sizeof(settings)];
    memcpy(before, &settings, sizeof(before));
    WatchfaceEventData data = {
        .received = mask,
        .parsed = parsed ? mask : 0,
        .temp_unit = -1,
        .theme = -1,
        .battery_orientation = 2,
        .steps_goal = 0};
    watchface_apply_received_data(&data, &settings);
    cl_assert(memcmp(&settings, before, sizeof(before)) == 0);
    cl_assert(!data.settings_changed && test_watchface.updates == 0);
  }
}

void test_runtime__climate_completeness(
    void) {
  const WatchfaceDataMask required_weather =
      WATCHFACE_DATA_TEMPERATURE | WATCHFACE_DATA_WEATHER_CONDITION;
  const WatchfaceDataMask parts[] = {
      WATCHFACE_DATA_TEMPERATURE,
      WATCHFACE_DATA_WEATHER_CONDITION,
      WATCHFACE_DATA_IS_DAY};
  for (unsigned combination = 0; combination < 8; ++combination) {
    test_context("weather parsed combination=%u", combination);
    test_watchface_reset();
    WatchfaceSettings settings = default_settings();
    WatchfaceDataMask parsed = 0;
    for (unsigned bit = 0; bit < 3; ++bit)
      if (combination & (1u << bit)) parsed |= parts[bit];
    WatchfaceEventData data = {
        .received = required_weather | WATCHFACE_DATA_IS_DAY,
        .parsed = parsed,
        .temperature_celsius_tenths = -125,
        .weather_condition = 63,
        .is_day = 0};
    watchface_apply_received_data(&data, &settings);
    cl_assert_equal_i(WF_SLOT_BIT(SLOT_CLIMATE), test_watchface.updates);
    cl_assert(test_watchface.dispatches == 1 && !data.settings_changed);
    const bool complete = (parsed & required_weather) == required_weather;
    cl_assert(data.current_climate.received);
    cl_assert_equal_i(complete, data.current_climate.complete);
    if (complete) {
      cl_assert_equal_i(-125, data.current_climate.celsius_tenths);
      cl_assert_equal_i(63, data.current_climate.weather_condition);
      cl_assert_equal_i((parsed & WATCHFACE_DATA_IS_DAY) ? 0 : -1, data.current_climate.is_day);
    }
  }
  for (size_t i = 0; i < ARRAY_LENGTH(parts); ++i) {
    test_context("parts row=%zu", i);
    test_watchface_reset();
    WatchfaceSettings settings = default_settings();
    WatchfaceEventData data = {.received = parts[i], .parsed = parts[i]};
    watchface_apply_received_data(&data, &settings);
    const bool weather_received = (parts[i] & required_weather) != 0;
    cl_assert_equal_i(weather_received, data.current_climate.received);
    cl_assert(!data.current_climate.complete);
    cl_assert_equal_i(weather_received ? WF_SLOT_BIT(SLOT_CLIMATE) : 0, test_watchface.updates);
  }
}

void test_runtime__climate_values_reach_dispatch_without_narrowing(
    void) {
  test_watchface_reset();
  WatchfaceSettings settings = default_settings();
  const WatchfaceDataMask fields =
      WATCHFACE_DATA_TEMPERATURE | WATCHFACE_DATA_WEATHER_CONDITION | WATCHFACE_DATA_IS_DAY;
  WatchfaceEventData data = {
      .received = fields,
      .parsed = fields,
      .temperature_celsius_tenths = 194,
      .weather_condition = 256,
      .is_day = 257};

  watchface_apply_received_data(&data, &settings);

  cl_assert_equal_i(WF_SLOT_BIT(SLOT_CLIMATE), test_watchface.updates);
  cl_assert(test_watchface.data.current_climate.complete);
  cl_assert_equal_i(256, test_watchface.data.current_climate.weather_condition);
  cl_assert_equal_i(257, test_watchface.data.current_climate.is_day);
}

void test_runtime__service_dispatch(
    void) {
  const struct {
    WatchfaceDataMask field;
    uint16_t update;
  } cases[] = {
      {WATCHFACE_DATA_TIME_TICK, WF_SLOT_BIT(SLOT_TIME)},
      {WATCHFACE_DATA_DATE_TICK, WF_SLOT_BIT(SLOT_DATE)},
      {WATCHFACE_DATA_BATTERY_EVENT, WF_SLOT_BIT(SLOT_BATTERY)},
      {WATCHFACE_DATA_BLUETOOTH, WF_SLOT_BIT(SLOT_BLUETOOTH)},
#ifdef PBL_HEALTH
      {WATCHFACE_DATA_HEALTH_EVENT, WF_SLOT_BIT(SLOT_BPM) | WF_SLOT_BIT(SLOT_STEPS)},
#endif
  };
  WatchfaceSettings settings = default_settings();
  for (size_t i = 0; i < ARRAY_LENGTH(cases); ++i) {
    test_context("cases row=%zu", i);
    test_watchface_reset();
    WatchfaceEventData data = {.received = cases[i].field};
    watchface_apply_received_data(&data, &settings);
    cl_assert_equal_i(0, test_watchface.updates);
    data.parsed = cases[i].field;
    watchface_apply_received_data(&data, &settings);
    cl_assert_equal_i(cases[i].update, test_watchface.updates);
  }
  test_watchface_reset();
  WatchfaceEventData location = {.received = WATCHFACE_DATA_LOCATION};
  watchface_apply_received_data(&location, &settings);
  cl_assert_equal_i(WF_SLOT_BIT(SLOT_LOCATION), test_watchface.updates);
  cl_assert(!location.settings_changed);
  test_watchface_reset();
  WatchfaceEventData combined = {.received = WATCHFACE_DATA_LOCATION};
  uint16_t expected = WF_SLOT_BIT(SLOT_LOCATION);
  for (size_t i = 0; i < ARRAY_LENGTH(cases); ++i) {
    test_context("cases row=%zu", i);
    combined.parsed |= cases[i].field;
    expected |= cases[i].update;
  }
  watchface_apply_received_data(&combined, &settings);
  cl_assert(test_watchface.dispatches == 1 && test_watchface.updates == expected);
  test_watchface_reset();
  WatchfaceEventData empty = {0};
  watchface_apply_received_data(&empty, &settings);
  watchface_apply_received_data(NULL, &settings);
  watchface_apply_received_data(&empty, NULL);
  cl_assert_equal_i(1, test_watchface.dispatches);
  cl_assert_equal_i(0, test_watchface.updates);
}

void test_runtime__health_event_dispatch(
    void) {
#ifdef PBL_HEALTH
  struct {
    HealthEventType event;
    uint16_t updates;
  } cases[] = {
      {HealthEventSignificantUpdate, WF_SLOT_BIT(SLOT_BPM) | WF_SLOT_BIT(SLOT_STEPS)},
      {HealthEventHeartRateUpdate, WF_SLOT_BIT(SLOT_BPM)},
      {HealthEventMovementUpdate, WF_SLOT_BIT(SLOT_STEPS)},
      {HealthEventSleepUpdate, 0},
      {HealthEventMetricAlert, 0},
      {HealthEventHRVUpdate, 0}};
  WatchfaceSettings settings = default_settings();
  for (size_t i = 0; i < ARRAY_LENGTH(cases); ++i) {
    test_context("health event=%d", cases[i].event);
    test_watchface_reset();
    WatchfaceEventData data = {
        .parsed = WATCHFACE_DATA_HEALTH_EVENT,
        .event_context = &cases[i].event};
    watchface_apply_received_data(&data, &settings);
    cl_assert_equal_i(cases[i].updates, test_watchface.updates);
  }
#else
  test_skip("requires PBL_HEALTH");
#endif
}

void test_runtime__health_overrides(
    void) {
#ifdef PBL_HEALTH
  test_watchface_reset();
  WatchfaceSettings settings = default_settings();
  WatchfaceEventData data = {
      .received = WATCHFACE_DATA_ONESHOT_BPM | WATCHFACE_DATA_ONESHOT_STEPS,
      .oneshot_bpm = 72,
      .oneshot_steps = 12345};
  watchface_apply_received_data(&data, &settings);
  cl_assert(!test_watchface.bpm_calls && !test_watchface.steps_calls);
  data.parsed = WATCHFACE_DATA_ONESHOT_BPM;
  watchface_apply_received_data(&data, &settings);
  cl_assert(
      test_watchface.bpm_calls == 1 && test_watchface.bpm == 72 && !test_watchface.steps_calls);
  cl_assert_equal_i(WF_SLOT_BIT(SLOT_BPM), test_watchface.updates);
  cl_assert(!data.settings_changed);

  test_watchface_reset();
  data.parsed = WATCHFACE_DATA_ONESHOT_STEPS;
  watchface_apply_received_data(&data, &settings);
  cl_assert(
      test_watchface.steps_calls == 1 && test_watchface.steps == 12345 &&
      !test_watchface.bpm_calls);
  cl_assert_equal_i(WF_SLOT_BIT(SLOT_STEPS), test_watchface.updates);
  cl_assert(!data.settings_changed);
#else
  test_skip("requires PBL_HEALTH");
#endif
}
