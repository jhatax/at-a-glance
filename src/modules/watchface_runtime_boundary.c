#include "settings.h"
#include "watchface.h"

#ifdef PBL_HEALTH
#include "bpm.h"
#include "steps.h"

static void apply_oneshot_health_data(
    const WatchfaceEventData* data,
    WatchfaceUpdateMask* refresh);
#endif

static void apply_subscribed_service_updates(
    const WatchfaceEventData* data,
    WatchfaceUpdateMask* refresh);

// Function definitions
static void apply_settings_data(
    WatchfaceEventData* data,
    WatchfaceSettings* settings,
    WatchfaceUpdateMask* refresh) {
  if (!data || !settings || !refresh) {
    return;
  }

  int32_t previous = 0;

  if (data->parsed & WATCHFACE_DATA_THEME) {
    SupportedTheme previous = settings->theme;
    if (settings_set_theme(settings, data->theme) && (settings->theme != previous)) {
      *refresh |= WATCHFACE_REPAINT;
      data->settings_changed = true;
    }
  }

  if (data->parsed & WATCHFACE_DATA_TEMP_UNIT) {
    previous = settings->temp_unit;
    if (settings_set_temp_unit(settings, data->temp_unit) && (settings->temp_unit != previous)) {
      *refresh |= WATCHFACE_UPDATE_TEMP_UNIT;
    }
  }

  if (data->parsed & WATCHFACE_DATA_BATTERY_ORIENTATION) {
    previous = settings->battery_orientation;
    if (settings_set_battery_orientation(settings, data->battery_orientation) &&
        (settings->battery_orientation != previous)) {
      *refresh |= WATCHFACE_UPDATE_BATTERY_ORIENTATION;
      data->settings_changed = true;
    }
  }

#ifdef PBL_HEALTH
  if (data->parsed & WATCHFACE_DATA_STEPS_GOAL) {
    previous = settings->steps_goal;
    if (settings_set_steps_goal(settings, data->steps_goal) && (settings->steps_goal != previous)) {
      *refresh |= WATCHFACE_UPDATE_HEALTH;
      data->settings_changed = true;
    }
  }
#endif
}

static const WatchfaceDataMask c_weather_mask =
    WATCHFACE_DATA_TEMPERATURE | WATCHFACE_DATA_WEATHER_CONDITION | WATCHFACE_DATA_IS_DAY;

static void apply_location_data(
    const WatchfaceEventData* data,
    WatchfaceUpdateMask* refresh) {
  if (!data || !refresh) {
    return;
  }

  if (data->received & WATCHFACE_DATA_LOCATION) {
    // Data was received; should be refreshed
    // If data couldn't be parsed, refresh will show out of range text
    *refresh |= WATCHFACE_UPDATE_LOCATION;
  }
}

static void apply_weather_data(
    WatchfaceEventData* data,
    WatchfaceUpdateMask* refresh) {
  if (!data || !refresh) {
    return;
  }

  if (data->received & c_weather_mask) {
    data->current_climate.received = true;
    // Data was received; should be refreshed
    // If data couldn't be parsed, refresh will display "Unavailable state"
    *refresh |= WATCHFACE_UPDATE_CLIMATE;
    if (c_weather_mask == (data->parsed & c_weather_mask)) {
      data->current_climate.celsius_tenths = data->temperature_celsius_tenths;
      data->current_climate.weather_condition = data->weather_condition;
      data->current_climate.is_day = data->is_day;
      data->current_climate.complete = true;
    }
  }
}

static void apply_subscribed_service_updates(
    const WatchfaceEventData* data,
    WatchfaceUpdateMask* refresh) {
  if (!data || !refresh) {
    return;
  }

  if (data->parsed & WATCHFACE_DATA_TIME_TICK) {
    *refresh |= WATCHFACE_UPDATE_TIME;
  }
  if (data->parsed & WATCHFACE_DATA_DATE_TICK) {
    *refresh |= WATCHFACE_UPDATE_DATE;
  }
  if (data->parsed & WATCHFACE_DATA_BATTERY_EVENT) {
    *refresh |= WATCHFACE_UPDATE_BATTERY;
  }

  if (data->parsed & WATCHFACE_DATA_BLUETOOTH) {
    *refresh |= WATCHFACE_UPDATE_BLUETOOTH;
  }

#ifdef PBL_HEALTH
  if (data->parsed & WATCHFACE_DATA_HEALTH_EVENT) {
    *refresh |= WATCHFACE_UPDATE_HEALTH;
  }
#endif
}

#ifdef PBL_HEALTH
// Applying this data is based on user message
// Clearing runtime values is module responsibility
static void apply_oneshot_health_data(
    const WatchfaceEventData* data,
    WatchfaceUpdateMask* refresh) {
  if (!data || !refresh) {
    return;
  }

  if (data->parsed & WATCHFACE_DATA_ONESHOT_BPM) {
    bpm_module_oneshot_set_bpm(data->oneshot_bpm);
    *refresh |= WATCHFACE_UPDATE_HEALTH;
  }

  if (data->parsed & WATCHFACE_DATA_ONESHOT_STEPS) {
    steps_module_oneshot_set_steps(data->oneshot_steps);
    *refresh |= WATCHFACE_UPDATE_HEALTH;
  }
}
#endif

void watchface_apply_received_data(
    WatchfaceEventData* data,
    WatchfaceSettings* settings) {
  if (!data || !settings) {
    return;
  }

  WatchfaceUpdateMask refresh = WATCHFACE_UPDATE_NONE;

  apply_subscribed_service_updates(data, &refresh);
  apply_settings_data(data, settings, &refresh);
  apply_weather_data(data, &refresh);
  apply_location_data(data, &refresh);

#ifdef PBL_HEALTH
  apply_oneshot_health_data(data, &refresh);
#endif

  watchface_action_updates(refresh, data);
}
