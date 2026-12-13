#include "ataglance_message_parser.h"

#include <stdint.h>
#include <string.h>

/*
 * File invariants:
 *
 * - parse raw tuples into WatchfaceEventData only
 *   This file translates AppMessage tuples into caller-owned event data and
 *   parsed/received masks.
 *
 * - no runtime side effects
 *   This file must not persist settings, update services, call watchface
 *   runtime APIs, or make repaint/refresh decisions.
 *
 * - no transport-handler ownership
 *   Inbox/outbox callbacks, AppMessage sizing, open/retry logic, and outbox
 *   sends belong to the Pebble messages handler.
 *
 * - no layout, palette, or module behavior leakage
 *   Parsing ends at typed event data. Visual and runtime behavior begin
 *   elsewhere.
 */

void parse_int_tuple(
    DictionaryIterator* iter,
    uint32_t key,
    WatchfaceEventData* data,
    WatchfaceDataMask mask,
    int* value) {
  if (!iter || !data || !value) {
    return;
  }

  Tuple* tuple = dict_find(iter, key);
  if (!tuple) {
    return;
  }

  data->received = (WatchfaceDataMask)(data->received | mask);
  if (tuple_to_int(tuple, value)) {
    data->parsed = (WatchfaceDataMask)(data->parsed | mask);
  } else {
    APP_LOG(APP_LOG_LEVEL_WARNING, "AppMessage inbox invalid int tuple: key=%lu", key);
  }
}

void parse_string_tuple(
    DictionaryIterator* iter,
    uint32_t key,
    WatchfaceEventData* data,
    WatchfaceDataMask mask,
    char* value,
    uint8_t max_len) {
  if (!iter || !data || !value || !max_len) {
    return;
  }

  Tuple* tuple = dict_find(iter, key);
  if (!tuple) {
    return;
  }

  data->received = (WatchfaceDataMask)(data->received | mask);
  if (tuple_to_string(tuple, value, max_len)) {
    data->parsed = (WatchfaceDataMask)(data->parsed | mask);
  } else {
    APP_LOG(APP_LOG_LEVEL_WARNING, "AppMessage inbox invalid string tuple: key=%lu", key);
  }
}

bool parse_PKJS_sync(
    DictionaryIterator* iter) {
  if (iter) {
    int ready = 0;
    Tuple* tuple = dict_find(iter, MESSAGE_KEY_SYNC);
    if (tuple) {
      return tuple_to_int(tuple, &ready);
    }
  }
  return false;
}

void parse_settings_data(
    DictionaryIterator* iter,
    WatchfaceEventData* data) {
  if (!iter || !data) {
    return;
  }
  parse_int_tuple(iter, MESSAGE_KEY_TEMP_UNIT, data, WATCHFACE_DATA_TEMP_UNIT, &data->temp_unit);
  parse_int_tuple(iter, MESSAGE_KEY_THEME, data, WATCHFACE_DATA_THEME, &data->theme);
  parse_int_tuple(
      iter,
      MESSAGE_KEY_BATTERY_ORIENTATION,
      data,
      WATCHFACE_DATA_BATTERY_ORIENTATION,
      &data->battery_orientation);

#ifdef PBL_HEALTH
  parse_int_tuple(iter, MESSAGE_KEY_STEPS_GOAL, data, WATCHFACE_DATA_STEPS_GOAL, &data->steps_goal);
#endif
}

void parse_weather_and_location_data(
    DictionaryIterator* iter,
    WatchfaceEventData* data) {
  if (!iter || !data) {
    return;
  }

  parse_int_tuple(
      iter,
      MESSAGE_KEY_TEMPERATURE,
      data,
      WATCHFACE_DATA_TEMPERATURE,
      &data->temperature_celsius_tenths);

  parse_int_tuple(
      iter,
      MESSAGE_KEY_WEATHER_CONDITION,
      data,
      WATCHFACE_DATA_WEATHER_CONDITION,
      &data->weather_condition);
  parse_int_tuple(iter, MESSAGE_KEY_IS_DAY, data, WATCHFACE_DATA_IS_DAY, &data->is_day);
  data->pin.received = false;
  parse_string_tuple(
      iter,
      MESSAGE_KEY_MAYBE_CURRENT_LOCATION,
      data,
      WATCHFACE_DATA_LOCATION,
      data->pin.name,
      ARRAY_LENGTH(data->pin.name));
  data->pin.received = data->received & WATCHFACE_DATA_LOCATION;
}

bool tuple_to_int(
    Tuple* tuple,
    int* value) {
  if (!tuple || !tuple->length || !value) {
    return false;
  }

  switch (tuple->type) {
    case TUPLE_INT:
      switch (tuple->length) {
        case 1:
          *value = tuple->value->int8;
          return true;
        case 2:
          *value = tuple->value->int16;
          return true;
        case 4:
          *value = tuple->value->int32;
          return true;
        default:
          return false;
      }
    case TUPLE_CSTRING: {
      const char* text = tuple->value->cstring;
      int parsed = 0;
      if (text[0] == '\0') {
        return false;
      }
      const size_t len = tuple->length;
      for (size_t i = 0; i < len && text[i] != '\0'; ++i) {
        if (text[i] < '0' || text[i] > '9') {
          return false;
        }
        int digit = text[i] - '0';
        if (parsed > (INT32_MAX - digit) / 10) {
          return false;
        }
        parsed = (parsed * 10) + digit;
      }
      *value = parsed;
      return true;
    }

    default:
      return false;
  }
}

bool tuple_to_string(
    Tuple* tuple,
    char* value,
    uint8_t max_len) {
  if (!tuple || !tuple->length || !value || !max_len || (TUPLE_CSTRING != tuple->type)) {
    return false;
  }

  size_t to_convert = HELPER_MIN(tuple->length, max_len);

  // If the empty string is sent, that means location couldn't be found
  snprintf(value, to_convert, "%s", tuple->value->cstring);
  return true;
}
