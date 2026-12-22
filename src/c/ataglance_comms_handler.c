#include "ataglance_comms_adapter.h"
#include "ataglance_message_parser.h"
#include "modules/settings.h"

/*
 * File invariants:
 *
 * - own Pebble AppMessage transport behavior
 *   This file owns inbox/outbox callbacks, AppMessage sizing/opening, retry
 *   behavior, and app-owned startup sync sends.
 *
 * - parse, then delegate
 *   Inbox handling may build WatchfaceEventData through parser helpers and then
 *   delegate the resolved payload back to ataglance.c.
 *
 * - no settings persistence or runtime interpretation ownership
 *   This file must not decide repaint versus refresh, mutate persisted
 *   settings, or apply feature/runtime policy beyond transport handling.
 *
 * - no layout, palette, or module behavior leakage
 *   AppMessage transport ends at parsed event data and adapter callbacks.
 */

#define APP_MESSAGE_CONFIG_VALUE_SIZE 2
#define APP_MESSAGE_OUTBOX_SIZE 64

#define MESSAGE_SEND_RETRY_MS 1000
#define MAX_ATTEMPTS 4

typedef struct {
  uint8_t attempts;
  AppTimer* timer;
} MessageContainer;

static MessageContainer sync_msg = {0};
static MessageContainer settings_msg = {0};
static MessageContainer init_msg = {0};

void attempt_inbox_initialization(void* context);
static void respond_to_sync();
static void send_settings();
static void try_sync(void* context);
static void try_settings_send(void* context);
static void retry_sync();
static void retry_settings_send();

// AppMessage initialization.
uint32_t app_message_inbox_size() {
  // Inbound tuples, in order:
  // Refer to package.json for tuple ordering
  // Key-name | Key-Value | Size
  // 1. TEMP_UNIT | 10001 | APP_MESSAGE_CONFIG_VALUE_SIZE
  // 2. TEMPERATURE | 10002 | sizeof(int32_t)
  // 3. WEATHER_CONDITION | 10003 | sizeof(int32_t)
  // 4. IS_DAY | 10004 | sizeof(int32_t)
  // 5. THEME | 10005 | APP_MESSAGE_CONFIG_VALUE_SIZE
  // 6. STEPS_GOAL | 10006 | sizeof(int32_t)
  // STEPS_GOAL_CUSTOM (7) and STEPS_GOAL_PRESET (8) do not cross the JS<->C boundary
  // these two are processed in the handler for WebViewClosed.
  // 7. MAYBE_CURRENT_LOCATION | 10009 | WATCHFACE_EVENT_LOCATION_BUFFER_SIZE, including the
  // terminator
  // 8. SYNC | 10010 | sizeof(int32_t)
  // 9. BATTERY_ORIENTATION | 10011 | APP_MESSAGE_CONFIG_VALUE_SIZE
  //
  // One-shot-only tuples:
  // 10. ONESHOT_BPM | 10020 | sizeof(int32_t)
  // 11. ONESHOT_STEPS | 10021 | sizeof(int32_t)
#if defined(PBL_HEALTH)
  return dict_calc_buffer_size(
      11,  // tuples
      APP_MESSAGE_CONFIG_VALUE_SIZE,
      sizeof(int32_t),
      sizeof(int32_t),
      sizeof(int32_t),
      APP_MESSAGE_CONFIG_VALUE_SIZE,
      sizeof(int32_t),
      WATCHFACE_EVENT_LOCATION_BUFFER_SIZE,
      sizeof(int32_t),
      APP_MESSAGE_CONFIG_VALUE_SIZE,
      sizeof(int32_t),
      sizeof(int32_t));
#else
  return dict_calc_buffer_size(
      8,  // tuples
      APP_MESSAGE_CONFIG_VALUE_SIZE,
      sizeof(int32_t),
      sizeof(int32_t),
      sizeof(int32_t),
      APP_MESSAGE_CONFIG_VALUE_SIZE,
      WATCHFACE_EVENT_LOCATION_BUFFER_SIZE,
      sizeof(int32_t),
      APP_MESSAGE_CONFIG_VALUE_SIZE);
#endif
}

void initialize_inbox_outbox() {
  if (init_msg.timer) {
    app_timer_cancel(init_msg.timer);
    init_msg.timer = NULL;
  }
  init_msg.attempts = 0;

  attempt_inbox_initialization(NULL);
}

void attempt_inbox_initialization(
    void* ctx) {
  // We got here because we were called -> by initialize_inbox_outbox or a timer fired
  // therefore, we should reset the timer to NULL
  if (init_msg.timer) {
    app_timer_cancel(init_msg.timer);
    init_msg.timer = NULL;
  }
  // Record this as an attempt
  ++(init_msg.attempts);
  AppMessageResult result = app_message_open(
      HELPER_MAX(APP_MESSAGE_INBOX_SIZE_MINIMUM, app_message_inbox_size()),
      APP_MESSAGE_OUTBOX_SIZE_MINIMUM);
  if (result != APP_MSG_OK) {
    // Retry up to 4-times
    if (init_msg.attempts < MAX_ATTEMPTS) {
      init_msg.timer = app_timer_register(
          init_msg.attempts * MESSAGE_SEND_RETRY_MS,
          attempt_inbox_initialization,
          NULL);
    } else {
      // This means no more attempts should be made
      if (init_msg.timer) {
        app_timer_cancel(init_msg.timer);
        init_msg.timer = NULL;
      }
    }
    return;
  }
}

// Incoming messages and refresh requests.
void inbox_received_handler(
    DictionaryIterator* iter,
    void* context) {
  if (!context) {
    return;
  }

  if (!iter) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "AppMessage inbox received NULL iterator");
    return;
  }
  WatchfaceSettings* settings = (WatchfaceSettings*)context;
  if (!settings) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "AppMessage context should never be NULL");
    return;
  }
  if (parse_PKJS_sync(iter)) {
    respond_to_sync();
  }

  // Sometimes, PKJS can coalesce messages, so don't assume
  // that the sentinel is being sent as its own message
  WatchfaceEventData data = {0};
  parse_settings_data(iter, &data);
  parse_weather_and_location_data(iter, &data);

#ifdef PBL_HEALTH
  // Parse one-shot health data
  parse_int_tuple(
      iter,
      WATCHFACE_ONESHOT_MESSAGE_KEY_BPM,
      &data,
      WATCHFACE_DATA_ONESHOT_BPM,
      &data.oneshot_bpm);
  parse_int_tuple(
      iter,
      WATCHFACE_ONESHOT_MESSAGE_KEY_STEPS,
      &data,
      WATCHFACE_DATA_ONESHOT_STEPS,
      &data.oneshot_steps);
#endif

  // A side-effect of applying settings to the pointer is that if settings change,
  // the app_message_context is changed under the covers.
  watchface_apply_received_data(&data, settings);

  // It is critical that we are deliberately frugal with writing to persisted storage
  // We should persist only if a setting has changed vs. all the time.
  // Additionally, check whether a new refresh cycle needs to be initiated
  // We don't need to inform PKJS because that layer has its own copy of settings
  if (data.settings_changed && settings_save(settings)) send_settings();
}

static bool write_setting_to_dict(
    DictionaryIterator* iter) {
  if (!iter) return false;

  const WatchfaceSettings* settings = (WatchfaceSettings*)app_message_get_context();
  if (!settings) return false;

  const int theme = settings->theme;
  if (is_theme_valid(theme)) {
    if (is_theme_mixed(theme)) {
      dict_write_uint8(iter, MESSAGE_KEY_THEME_MIXED, 1);
      dict_write_uint8(iter, MESSAGE_KEY_LIGHT_THEME, settings->theme & LIGHT_THEME_MASK);
      dict_write_uint8(iter, MESSAGE_KEY_DARK_THEME, settings->theme & DARK_THEME_MASK);
    } else {
      dict_write_uint8(iter, MESSAGE_KEY_THEME, settings->theme);
    }
  }
  dict_write_uint8(iter, MESSAGE_KEY_BATTERY_ORIENTATION, settings->battery_orientation);
#ifdef PBL_HEALTH
  dict_write_uint32(iter, MESSAGE_KEY_STEPS_GOAL, settings->steps_goal);
#endif
  return true;
}

static void respond_to_sync() {
  if (sync_msg.timer) {
    app_timer_cancel(sync_msg.timer);
    sync_msg.timer = NULL;
  }

  sync_msg.attempts = 0;
  // Doesn't use the context but needed for app_timer_callbacks
  try_sync(NULL);
}

// Send Settings to Clay
static void send_settings() {
  if (settings_msg.timer) {
    app_timer_cancel(settings_msg.timer);
    settings_msg.timer = NULL;
  }
  settings_msg.attempts = 0;
  // Doesn't use the context; don't pass it around
  try_settings_send(NULL);
}

static void try_sync(
    void* ctx) {
  // Set the retry-timer to NULL => we got here for 2-reasons:
  // 1. a direct-call from respond_to_sync; or
  // 2. the timer fired after interval elapsed
  // In both cases, we need to start again with a clean retry_timer.
  if (sync_msg.timer) {
    app_timer_cancel(sync_msg.timer);
    sync_msg.timer = NULL;
  }
  // Record this as an attempt
  ++(sync_msg.attempts);

  // IF BLE connection is enabled
  if (connection_service_peek_pebble_app_connection()) {
    DictionaryIterator* iter = NULL;
    AppMessageResult result = app_message_outbox_begin(&iter);
    if (result == APP_MSG_OK && iter) {
      dict_write_uint8(iter, MESSAGE_KEY_SYNC, 1);
      (void)write_setting_to_dict(iter);
      result = app_message_outbox_send();
      // Delivery failure needs to be handled in outbox_failed_callback.
      if (result == APP_MSG_OK) {
        return;
      }
    }
  }

  // If we make it to here, a retry needs to be scheduled
  retry_sync();
}

static void retry_sync() {
  if (sync_msg.timer) return;

  if (sync_msg.attempts < MAX_ATTEMPTS) {
    // Doesn't use the context; don't pass it around
    sync_msg.timer = app_timer_register(MESSAGE_SEND_RETRY_MS * sync_msg.attempts, try_sync, NULL);
  } else {
    // This means no more attempts should be made
    if (sync_msg.timer) {
      app_timer_cancel(sync_msg.timer);
      sync_msg.timer = NULL;
    }
  }
}

static void try_settings_send(
    void* ctx) {
  // Set the retry-timer to NULL => we got here for 2-reasons:
  // 1. a direct-call from send_setings; or
  // 2. the timer fired after interval elapsed
  // In both cases, we need to start again with a clean retry_timer.
  if (settings_msg.timer) {
    app_timer_cancel(settings_msg.timer);
    settings_msg.timer = NULL;
  }
  // Record this as an attempt
  ++(settings_msg.attempts);

  // IF BLE connection is enabled
  if (connection_service_peek_pebble_app_connection()) {
    DictionaryIterator* iter = NULL;
    AppMessageResult result = app_message_outbox_begin(&iter);
    if (result == APP_MSG_OK && iter && write_setting_to_dict(iter)) {
      result = app_message_outbox_send();
      // Delivery failure needs to be handled in outbox_failed_callback.
      if (result == APP_MSG_OK) {
        return;
      }
    }
  }
  // If we make it to here, a retry needs to be scheduled
  retry_settings_send();
}

void retry_settings_send() {
  if (settings_msg.timer) return;
  if (settings_msg.attempts < MAX_ATTEMPTS) {
    // Doesn't use the context; don't pass it around
    settings_msg.timer =
        app_timer_register(MESSAGE_SEND_RETRY_MS * settings_msg.attempts, try_settings_send, NULL);
  } else {
    // This means no more attempts should be made
    if (settings_msg.timer) {
      app_timer_cancel(settings_msg.timer);
      settings_msg.timer = NULL;
    }
  }
}

// Inbox, Outbox Callbacks
void inbox_dropped_callback(
    AppMessageResult reason,
    void* context) {}

// Send failed; retry
void outbox_failed_callback(
    DictionaryIterator* iter,
    AppMessageResult reason,
    void* ctx) {
  if (!iter) return;
  Tuple* tuple = dict_find(iter, MESSAGE_KEY_SYNC);
  if (tuple) {
    // Request another sync.
    // When it is attempted, the #attempts wi[l be updated.
    retry_sync();
  } else {
    // Request another settings send.
    // When it is attempted, the #attempts wi[l be updated.
    retry_settings_send();
  }
}

// Send succeeded
void outbox_sent_callback(
    DictionaryIterator* iter,
    void* ctx) {}
