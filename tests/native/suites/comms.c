#include "c/ataglance_comms_adapter.h"
#include "test_mocks.h"
#include "test_runner.h"

// Suite: communications initialization, retries, inbox handling, and persistence.
// Clar lifecycle: cleanup runs after each case; cases initialize their dependencies.
void test_comms__cleanup(
    void) {
  // Cancel pending initialization before resetting the platform mocks.
  test_pebble.open_result = APP_MSG_OK;
  initialize_inbox_outbox();
  test_pebble_reset();
}

// Suite helpers: called explicitly by test cases.
// Start each sync scenario with fresh dependencies and initialized communications.
static void start_comms_scenario(
    WatchfaceSettings* settings) {
  test_pebble_reset();
  test_storage_reset();
  test_watchface_reset();
  settings_load(settings);
  test_storage_write_calls = 0;
  app_message_set_context(settings);
  initialize_inbox_outbox();
}

static void receive_value(
    WatchfaceSettings* settings,
    uint32_t key,
    int32_t value) {
  DictionaryIterator iter = {0};
  TestTuple tuple;
  test_dict_int(&iter, &tuple, key, value);
  inbox_received_handler(&iter, settings);
}

static void receive_sync(
    WatchfaceSettings* settings) {
  receive_value(settings, MESSAGE_KEY_SYNC, 1);
}

static void assert_outbox_value(
    uint32_t key,
    TupleType type,
    uint16_t size,
    uint32_t expected) {
  Tuple* tuple = dict_find(test_outbox(), key);
  cl_assert(tuple);
  cl_assert_equal_i(type, tuple->type);
  cl_assert_equal_i(size, tuple->length);
  if (size == sizeof(uint32_t)) {
    cl_assert_equal_i(expected, tuple->value->uint32);
  } else {
    cl_assert_equal_i(expected, tuple->value->uint8);
  }
}

// Test cases.
void test_comms__open_retries(
    void) {
  test_pebble_reset();
  test_pebble.open_result = APP_MSG_BUSY;
  initialize_inbox_outbox();
  cl_assert(test_pebble.opens == 1 && test_active_timers() == 1);
  for (unsigned attempt = 2; attempt <= 4; ++attempt) {
    cl_assert_equal_i((attempt - 1) * 1000, test_next_timer_delay());
    test_fire_timer();
    cl_assert_equal_i(attempt, test_pebble.opens);
    cl_assert_equal_i((attempt < 4), test_active_timers());
  }
  // Exhaustion stops. A later initialization starts a fresh bounded sequence.
  test_pebble.open_result = APP_MSG_OK;
  initialize_inbox_outbox();
  cl_assert(test_pebble.opens == 5 && !test_active_timers());
#ifdef PBL_HEALTH
  // Three settings, seven readings and flags, and one location string.
  cl_assert_equal_i(
      sizeof(uint8_t) + 11 * sizeof(Tuple) + 3 * sizeof(uint16_t) + 7 * sizeof(uint32_t) +
          WATCHFACE_EVENT_LOCATION_BUFFER_SIZE,
      test_pebble.inbox_size);
#else
  cl_assert_equal_i(124, test_pebble.inbox_size);
#endif
  cl_assert_equal_i(APP_MESSAGE_OUTBOX_SIZE_MINIMUM, test_pebble.outbox_size);
}

void test_comms__reinitialize_cancels_timer(
    void) {
  test_pebble_reset();
  test_pebble.open_result = APP_MSG_BUSY;
  initialize_inbox_outbox();
  cl_assert_equal_i(1, test_active_timers());
  initialize_inbox_outbox();
  cl_assert(test_pebble.cancellations == 1 && test_active_timers() == 1);
  cl_assert_equal_i(1000, test_next_timer_delay());
  test_pebble.open_result = APP_MSG_OK;
  test_fire_timer();
  cl_assert(test_pebble.opens == 3 && !test_active_timers());
}

void test_comms__sync_failure_paths(
    void) {
  enum { NO_CONNECTION, BEGIN_BUSY, NULL_OUTBOX, SEND_BUSY, ACK_TIMEOUT };
  // The default fixed-theme reply writes SYNC, theme, orientation, and a Health-only goal.
#ifdef PBL_HEALTH
  const unsigned sync_tuple_count = 4;
#else
  const unsigned sync_tuple_count = 3;
#endif
  const struct {
    const char* name;
    unsigned begins, writes, sends;
  } scenarios[] = {
      [NO_CONNECTION] = {"no connection", 0, 0, 0},
      [BEGIN_BUSY] = {"outbox begin busy", 4, 0, 0},
      [NULL_OUTBOX] = {"missing outbox iterator", 4, 0, 0},
      [SEND_BUSY] = {"outbox send busy", 4, 4 * sync_tuple_count, 4},
      [ACK_TIMEOUT] = {"delivery acknowledgment timeout", 4, 4 * sync_tuple_count, 4},
  };
  // Each transport failure must use the same four-attempt budget.
  for (size_t failure = 0; failure < ARRAY_LENGTH(scenarios); ++failure) {
    test_context("sync failure=%s", scenarios[failure].name);
    WatchfaceSettings settings;
    start_comms_scenario(&settings);
    switch (failure) {
      case NO_CONNECTION:
        test_pebble.connected = false;
        break;
      case BEGIN_BUSY:
        test_pebble.begin_result = APP_MSG_BUSY;
        break;
      case NULL_OUTBOX:
        test_pebble.null_outbox = true;
        break;
      case SEND_BUSY:
        test_pebble.send_result = APP_MSG_BUSY;
        break;
      case ACK_TIMEOUT:
        break;  // The API accepts the message; delivery fails asynchronously.
    }
    receive_sync(&settings);
    for (unsigned attempt = 1; attempt < 4; ++attempt) {
      if (failure == ACK_TIMEOUT)
        outbox_failed_callback(test_outbox(), APP_MSG_SEND_TIMEOUT, &settings);
      cl_assert_equal_i(1, test_active_timers());
      cl_assert_equal_i(attempt * 1000, test_next_timer_delay());
      test_fire_timer();
    }
    if (failure == ACK_TIMEOUT)
      outbox_failed_callback(test_outbox(), APP_MSG_SEND_TIMEOUT, &settings);
    cl_assert_equal_i(0, test_active_timers());
    cl_assert_equal_i(scenarios[failure].begins, test_pebble.begins);
    cl_assert_equal_i(scenarios[failure].writes, test_pebble.writes);
    cl_assert_equal_i(scenarios[failure].sends, test_pebble.sends);
    cl_assert(!test_storage_write_calls);
  }
}

void test_comms__sync_recovery_and_ack(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  test_pebble.connected = false;
  receive_sync(&settings);
  cl_assert_equal_i(1, test_active_timers());
  test_pebble.connected = true;
  test_fire_timer();
  cl_assert(test_pebble.sends == 1 && !test_active_timers());
  assert_outbox_value(MESSAGE_KEY_SYNC, TUPLE_UINT, sizeof(uint8_t), 1);
  assert_outbox_value(MESSAGE_KEY_THEME, TUPLE_UINT, sizeof(uint8_t), settings.theme);
  assert_outbox_value(
      MESSAGE_KEY_BATTERY_ORIENTATION,
      TUPLE_UINT,
      sizeof(uint8_t),
      settings.battery_orientation);
#ifdef PBL_HEALTH
  assert_outbox_value(MESSAGE_KEY_STEPS_GOAL, TUPLE_UINT, sizeof(uint32_t), settings.steps_goal);
#else
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_STEPS_GOAL));
#endif
  outbox_failed_callback(test_outbox(), APP_MSG_SEND_TIMEOUT, &settings);
  cl_assert_equal_i(2000, test_next_timer_delay());
  test_fire_timer();
  outbox_sent_callback(test_outbox(), &settings);
  cl_assert(test_pebble.sends == 2 && !test_active_timers());
}

void test_comms__resync_replaces_retry(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  test_pebble.connected = false;
  receive_sync(&settings);
  test_fire_timer();
  cl_assert_equal_i(2000, test_next_timer_delay());
  receive_sync(&settings);
  cl_assert(test_pebble.cancellations == 1 && test_next_timer_delay() == 1000);
  for (unsigned attempt = 1; attempt < 4; ++attempt) test_fire_timer();
  cl_assert_equal_i(0, test_active_timers());
  // Phone-app resync remains available after exhaustion.
  test_pebble.connected = true;
  receive_sync(&settings);
  cl_assert_equal_i(1, test_pebble.sends);
  outbox_sent_callback(test_outbox(), &settings);
}

void test_comms__coalesced_inbox(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  DictionaryIterator iter = {0};
  TestTuple tuples[8];
  test_dict_int(&iter, &tuples[0], MESSAGE_KEY_SYNC, 1);
  test_dict_int(&iter, &tuples[1], MESSAGE_KEY_TEMP_UNIT, TEMP_UNIT_C);
  test_dict_int(&iter, &tuples[2], MESSAGE_KEY_TEMPERATURE, 215);
  test_dict_int(&iter, &tuples[3], MESSAGE_KEY_WEATHER_CONDITION, 3);
  test_dict_int(&iter, &tuples[4], MESSAGE_KEY_IS_DAY, 1);
  test_dict_string(&iter, &tuples[5], MESSAGE_KEY_MAYBE_CURRENT_LOCATION, "San Jose");
  test_dict_int(&iter, &tuples[6], 10020, 72);
  test_dict_int(&iter, &tuples[7], 10021, 12345);
  inbox_received_handler(&iter, &settings);
  cl_assert(test_pebble.sends == 1 && settings.temp_unit == TEMP_UNIT_C);
  cl_assert_equal_i(0, test_storage_write_calls);
  cl_assert_equal_i(1, test_watchface.dispatches);
  uint16_t expected =
      WF_SLOT_BIT(SLOT_CLIMATE) | WF_SLOT_BIT(SLOT_LOCATION) | WF_SLOT_BIT(SLOT_TEMP_UNIT);
#ifdef PBL_HEALTH
  expected |= WF_SLOT_BIT(SLOT_BPM) | WF_SLOT_BIT(SLOT_STEPS);
  cl_assert(test_watchface.bpm == 72 && test_watchface.steps == 12345);
#endif
  cl_assert_equal_i(expected, test_watchface.updates);
  cl_assert(test_watchface.data.current_climate.complete);
  cl_assert_equal_i(215, test_watchface.data.current_climate.celsius_tenths);
  cl_assert(strcmp(test_watchface.data.pin.name, "San Jose") == 0);
  inbox_received_handler(&iter, &settings);
  cl_assert_equal_i(0, test_storage_write_calls);
  outbox_sent_callback(test_outbox(), &settings);
}

void test_comms__inbox_persistence_policy(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  DictionaryIterator iter = {0};
  TestTuple tuple;
  test_dict_int(&iter, &tuple, MESSAGE_KEY_TEMP_UNIT, 99);
  inbox_received_handler(&iter, &settings);
  cl_assert(!test_storage_write_calls && !test_pebble.sends);
  cl_assert_equal_i(TEMP_UNIT_DEFAULT, settings.temp_unit);
  iter = (DictionaryIterator){0};
  test_dict_int(&iter, &tuple, MESSAGE_KEY_TEMPERATURE, 200);
  inbox_received_handler(&iter, &settings);
  cl_assert(!test_storage_write_calls && test_watchface.data.current_climate.received);
  cl_assert(!test_watchface.data.current_climate.complete);
  iter = (DictionaryIterator){0};
  int orientation = !settings.battery_orientation;
  test_dict_int(&iter, &tuple, MESSAGE_KEY_BATTERY_ORIENTATION, orientation);
  inbox_received_handler(&iter, &settings);
  cl_assert_equal_i(orientation, settings.battery_orientation);
  cl_assert_equal_i(1, test_storage_write_calls);
  cl_assert_equal_i(1, test_pebble.sends);
  assert_outbox_value(MESSAGE_KEY_THEME, TUPLE_UINT, sizeof(uint8_t), settings.theme);
  assert_outbox_value(MESSAGE_KEY_BATTERY_ORIENTATION, TUPLE_UINT, sizeof(uint8_t), orientation);
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_SYNC));
  outbox_failed_callback(test_outbox(), APP_MSG_SEND_TIMEOUT, &settings);
  cl_assert_equal_i(1000, test_next_timer_delay());
  test_fire_timer();
  cl_assert_equal_i(2, test_pebble.sends);
  assert_outbox_value(MESSAGE_KEY_BATTERY_ORIENTATION, TUPLE_UINT, sizeof(uint8_t), orientation);
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_SYNC));
  outbox_sent_callback(test_outbox(), &settings);
  cl_assert_equal_i(0, test_active_timers());
  inbox_received_handler(&iter, &settings);
  cl_assert_equal_i(1, test_storage_write_calls);
  ((Tuple*)tuple.bytes)->value->int32 = BATTERY_ORIENTATION_VERT_RIGHT + 1;
  inbox_received_handler(&iter, &settings);
  cl_assert_equal_i(orientation, settings.battery_orientation);
  cl_assert_equal_i(1, test_storage_write_calls);
  test_storage_write_result = -1;
  iter = (DictionaryIterator){0};
  test_dict_int(&iter, &tuple, MESSAGE_KEY_BATTERY_ORIENTATION, !orientation);
  inbox_received_handler(&iter, &settings);
  cl_assert_equal_i(2, test_storage_write_calls);
  cl_assert_equal_i(2, test_pebble.sends);
  unsigned writes = test_storage_write_calls;
  test_watchface_reset();
  inbox_received_handler(NULL, &settings);
  inbox_received_handler(&iter, NULL);
  inbox_dropped_callback(APP_MSG_BUSY, &settings);
  cl_assert(!test_watchface.dispatches && test_storage_write_calls == writes);
}

void test_comms__step_goals_round_trip_as_one_numeric_value(
    void) {
#ifdef PBL_HEALTH
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  const uint32_t goals[] = {8000, 12345};
  for (size_t i = 0; i < ARRAY_LENGTH(goals); ++i) {
    test_context("goal=%u", goals[i]);
    receive_value(&settings, MESSAGE_KEY_STEPS_GOAL, goals[i]);
    cl_assert_equal_i(goals[i], settings.steps_goal);
    cl_assert_equal_i(i + 1, test_storage_write_calls);
    assert_outbox_value(MESSAGE_KEY_STEPS_GOAL, TUPLE_UINT, sizeof(uint32_t), goals[i]);
    cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_SYNC));
    outbox_sent_callback(test_outbox(), &settings);

    WatchfaceSettings reloaded = {0};
    settings_load(&reloaded);
    cl_assert_equal_i(goals[i], reloaded.steps_goal);
  }
  receive_sync(&settings);
  assert_outbox_value(MESSAGE_KEY_SYNC, TUPLE_UINT, sizeof(uint8_t), 1);
  assert_outbox_value(MESSAGE_KEY_STEPS_GOAL, TUPLE_UINT, sizeof(uint32_t), 12345);
#else
  test_skip("step-goal round trip requires PBL_HEALTH");
#endif
}

void test_comms__settings_reports_scheduled_then_fixed_theme(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  const SupportedTheme scheduled = PBL_IF_COLOR_ELSE(THEME_MIXED_CEL_OX, THEME_MIXED_BW_WB);
  receive_value(&settings, MESSAGE_KEY_THEME, scheduled);
  assert_outbox_value(MESSAGE_KEY_THEME_MIXED, TUPLE_UINT, sizeof(uint8_t), 1);
  assert_outbox_value(
      MESSAGE_KEY_LIGHT_THEME,
      TUPLE_UINT,
      sizeof(uint8_t),
      scheduled & LIGHT_THEME_MASK);
  assert_outbox_value(
      MESSAGE_KEY_DARK_THEME,
      TUPLE_UINT,
      sizeof(uint8_t),
      scheduled & DARK_THEME_MASK);
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_THEME));
  outbox_sent_callback(test_outbox(), &settings);

  receive_value(&settings, MESSAGE_KEY_THEME, THEME_W_ON_B);
  assert_outbox_value(MESSAGE_KEY_THEME, TUPLE_UINT, sizeof(uint8_t), THEME_W_ON_B);
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_THEME_MIXED));
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_LIGHT_THEME));
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_DARK_THEME));
  cl_assert_equal_i(2, test_storage_write_calls);
  cl_assert_equal_i(2, test_pebble.sends);

  WatchfaceSettings reloaded = {0};
  settings_load(&reloaded);
  cl_assert_equal_i(THEME_W_ON_B, reloaded.theme);
}

void test_comms__settings_retry_stops_after_four_attempts(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  receive_value(&settings, MESSAGE_KEY_BATTERY_ORIENTATION, !settings.battery_orientation);
  for (unsigned attempt = 1; attempt <= 4; ++attempt) {
    cl_assert_equal_i(attempt, test_pebble.sends);
    outbox_failed_callback(test_outbox(), APP_MSG_SEND_TIMEOUT, &settings);
    if (attempt < 4) {
      cl_assert_equal_i(1, test_active_timers());
      cl_assert_equal_i(attempt * 1000, test_next_timer_delay());
      test_fire_timer();
    }
  }
  cl_assert_equal_i(0, test_active_timers());
  cl_assert_equal_i(1, test_storage_write_calls);
}

void test_comms__settings_retry_and_sync_keep_independent_timers(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  test_pebble.connected = false;
  receive_sync(&settings);
  test_fire_timer();
  cl_assert_equal_i(2000, test_next_timer_delay());

  const int original = settings.battery_orientation;
  receive_value(&settings, MESSAGE_KEY_BATTERY_ORIENTATION, !original);
  cl_assert_equal_i(2, test_active_timers());
  receive_value(&settings, MESSAGE_KEY_BATTERY_ORIENTATION, original);
  cl_assert_equal_i(1, test_pebble.cancellations);
  cl_assert_equal_i(2, test_active_timers());
  cl_assert_equal_i(1000, test_next_timer_delay());

  test_pebble.connected = true;
  test_fire_timer();
  assert_outbox_value(MESSAGE_KEY_BATTERY_ORIENTATION, TUPLE_UINT, sizeof(uint8_t), original);
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_SYNC));
  outbox_sent_callback(test_outbox(), &settings);
  cl_assert_equal_i(1, test_active_timers());
  cl_assert_equal_i(2000, test_next_timer_delay());
  test_fire_timer();
  assert_outbox_value(MESSAGE_KEY_SYNC, TUPLE_UINT, sizeof(uint8_t), 1);
  cl_assert_equal_i(0, test_active_timers());
}

void test_comms__sync_does_not_retry_a_dictionary_write_failure(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  test_pebble.rejected_outbox_key = MESSAGE_KEY_SYNC;
  receive_sync(&settings);
  cl_assert_equal_i(1, test_pebble.begins);
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_SYNC));
  cl_assert_equal_i(0, test_active_timers());
}

void test_comms__late_sync_failure_keeps_one_retry(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  receive_sync(&settings);
  assert_outbox_value(MESSAGE_KEY_SYNC, TUPLE_UINT, sizeof(uint8_t), 1);

  // The old send is still in flight, so opening the outbox for the new reply fails.
  test_pebble.begin_result = APP_MSG_BUSY;
  receive_sync(&settings);
  cl_assert_equal_i(1, test_pebble.sends);
  cl_assert_equal_i(1, test_active_timers());
  cl_assert_equal_i(1000, test_next_timer_delay());

  outbox_failed_callback(test_outbox(), APP_MSG_SEND_TIMEOUT, &settings);
  cl_assert_equal_i(1, test_active_timers());
  cl_assert_equal_i(1000, test_next_timer_delay());

  test_pebble.begin_result = APP_MSG_OK;
  test_fire_timer();
  assert_outbox_value(MESSAGE_KEY_SYNC, TUPLE_UINT, sizeof(uint8_t), 1);
  cl_assert_equal_i(2, test_pebble.sends);
  cl_assert_equal_i(0, test_active_timers());
}

void test_comms__late_settings_failure_keeps_one_retry(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  const int original = settings.battery_orientation;
  receive_value(&settings, MESSAGE_KEY_BATTERY_ORIENTATION, !original);
  assert_outbox_value(MESSAGE_KEY_BATTERY_ORIENTATION, TUPLE_UINT, sizeof(uint8_t), !original);

  test_pebble.begin_result = APP_MSG_BUSY;
  receive_value(&settings, MESSAGE_KEY_BATTERY_ORIENTATION, original);
  cl_assert_equal_i(1, test_pebble.sends);
  cl_assert_equal_i(1, test_active_timers());
  cl_assert_equal_i(1000, test_next_timer_delay());

  outbox_failed_callback(test_outbox(), APP_MSG_SEND_TIMEOUT, &settings);
  cl_assert_equal_i(1, test_active_timers());
  cl_assert_equal_i(1000, test_next_timer_delay());

  test_pebble.begin_result = APP_MSG_OK;
  test_fire_timer();
  assert_outbox_value(MESSAGE_KEY_BATTERY_ORIENTATION, TUPLE_UINT, sizeof(uint8_t), original);
  cl_assert_equal_i(2, test_pebble.sends);
  cl_assert_equal_i(0, test_active_timers());
}

void test_comms__settings_does_not_retry_a_dictionary_write_failure(
    void) {
  WatchfaceSettings settings;
  start_comms_scenario(&settings);
  const int orientation = !settings.battery_orientation;
  test_pebble.rejected_outbox_key = MESSAGE_KEY_BATTERY_ORIENTATION;
  receive_value(&settings, MESSAGE_KEY_BATTERY_ORIENTATION, orientation);
  cl_assert_equal_i(1, test_pebble.begins);
  cl_assert_equal_p(NULL, dict_find(test_outbox(), MESSAGE_KEY_BATTERY_ORIENTATION));
  cl_assert_equal_i(0, test_active_timers());
  cl_assert_equal_i(orientation, settings.battery_orientation);
  cl_assert_equal_i(1, test_storage_write_calls);
}
