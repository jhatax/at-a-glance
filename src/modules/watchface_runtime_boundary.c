#include "settings.h"
#include "watchface.h"

#ifdef PBL_HEALTH
#include "bpm.h"
#include "steps.h"

static void apply_oneshot_health_data(
    const WatchfaceEventData* data,
    WFElementUpdateFlag* updates);
#endif

static void apply_subscribed_service_updates(
    const WatchfaceEventData* data,
    WFElementUpdateFlag* updates);

// Function definitions
static void apply_settings_data(
    WatchfaceEventData* data,
    WatchfaceSettings* settings,
    WFElementUpdateFlag* updates) {
  if (!data || !settings || !updates) {
    return;
  }

  int32_t previous = 0;

  if (data->parsed & WATCHFACE_DATA_THEME) {
    previous = settings->theme;
    if (settings_set_theme(settings, data->theme) &&
        (settings->theme != (SupportedTheme)previous)) {
      WF_SET(*updates, SLOT_REPAINT);
      data->settings_changed = true;
    }
  }

  if (data->parsed & WATCHFACE_DATA_TEMP_UNIT) {
    previous = settings->temp_unit;
    if (settings_set_temp_unit(settings, data->temp_unit) && (settings->temp_unit != previous)) {
      WF_SET(*updates, SLOT_TEMP_UNIT);
    }
  }

  if (data->parsed & WATCHFACE_DATA_BATTERY_ORIENTATION) {
    previous = settings->battery_orientation;
    if (settings_set_battery_orientation(settings, data->battery_orientation) &&
        (settings->battery_orientation != previous)) {
      WF_SET(*updates, SLOT_ORIENTATION);
      data->settings_changed = true;
    }
  }

#ifdef PBL_HEALTH
  if (data->parsed & WATCHFACE_DATA_STEPS_GOAL) {
    previous = settings->steps_goal;
    if (settings_set_steps_goal(settings, data->steps_goal) && (settings->steps_goal != previous)) {
      WF_SET(*updates, SLOT_STEPS);
      data->settings_changed = true;
    }
  }
#endif
}

static const WatchfaceDataMask c_weather_mask =
    WATCHFACE_DATA_TEMPERATURE | WATCHFACE_DATA_WEATHER_CONDITION;

static void apply_location_data(
    const WatchfaceEventData* data,
    WFElementUpdateFlag* updates) {
  if (!data || !updates) {
    return;
  }

  if (data->received & WATCHFACE_DATA_LOCATION) {
    // Data was received; should be updated
    // If data couldn't be parsed, update will show out of range text
    WF_SET(*updates, SLOT_LOCATION);
  }
}

static void apply_weather_data(
    WatchfaceEventData* data,
    WFElementUpdateFlag* updates) {
  if (!data || !updates) {
    return;
  }

  if (data->received & c_weather_mask) {
    data->current_climate.received = true;
    // Data was received; should be updated
    // If data couldn't be parsed, update will display "Unavailable state"
    WF_SET(*updates, SLOT_CLIMATE);
    if (c_weather_mask == (data->parsed & c_weather_mask)) {
      data->current_climate.celsius_tenths = data->temperature_celsius_tenths;
      data->current_climate.weather_condition = (int8_t)data->weather_condition;
      data->current_climate.is_day =
          (int8_t)((data->parsed & WATCHFACE_DATA_IS_DAY) ? data->is_day : -1);
      data->current_climate.complete = true;
    }
  }
}

static void apply_subscribed_service_updates(
    const WatchfaceEventData* data,
    WFElementUpdateFlag* updates) {
  if (!data || !updates) {
    return;
  }

  if (data->parsed & WATCHFACE_DATA_TIME_TICK) {
    WF_SET(*updates, SLOT_TIME);
  }
  if (data->parsed & WATCHFACE_DATA_DATE_TICK) {
    WF_SET(*updates, SLOT_DATE);
  }
  if (data->parsed & WATCHFACE_DATA_BATTERY_EVENT) {
    WF_SET(*updates, SLOT_BATTERY);
  }

  if (data->parsed & WATCHFACE_DATA_BLUETOOTH) {
    WF_SET(*updates, SLOT_BLUETOOTH);
  }
}

#ifdef PBL_HEALTH
// Applying this data is based on user message
// Clearing runtime values is module responsibility
static void apply_oneshot_health_data(
    const WatchfaceEventData* data,
    WFElementUpdateFlag* updates) {
  if (!data || !updates) {
    return;
  }

  if (data->parsed & WATCHFACE_DATA_ONESHOT_BPM) {
    bpm_module_oneshot_set_bpm(data->oneshot_bpm);
    WF_SET(*updates, SLOT_BPM);
  }

  if (data->parsed & WATCHFACE_DATA_ONESHOT_STEPS) {
    steps_module_oneshot_set_steps(data->oneshot_steps);
    WF_SET(*updates, SLOT_STEPS);
  }
}

static void apply_health_data(
    const WatchfaceEventData* data,
    WFElementUpdateFlag* updates) {
  if (!data || !updates) {
    return;
  }

  if (data->parsed & WATCHFACE_DATA_HEALTH_EVENT) {
    HealthEventType* type_ptr = ((HealthEventType*)data->event_context);
    HealthEventType type = (type_ptr) ? *type_ptr : HealthEventSignificantUpdate;

    switch (type) {
      case HealthEventSignificantUpdate:
        WF_SET(*updates, SLOT_STEPS);
        WF_SET(*updates, SLOT_BPM);
        break;
      case HealthEventHeartRateUpdate:
        WF_SET(*updates, SLOT_BPM);
        break;
      case HealthEventMovementUpdate:
        WF_SET(*updates, SLOT_STEPS);
        break;
      case HealthEventSleepUpdate:
      case HealthEventMetricAlert:
      case HealthEventHRVUpdate:
      default:
        break;
    }
  }
}
#endif

void watchface_apply_received_data(
    WatchfaceEventData* data,
    WatchfaceSettings* settings) {
  if (!data || !settings) {
    return;
  }

  WFElementUpdateFlag updates = {0};

  apply_subscribed_service_updates(data, &updates);
  apply_settings_data(data, settings, &updates);
  apply_weather_data(data, &updates);
  apply_location_data(data, &updates);

#ifdef PBL_HEALTH
  apply_oneshot_health_data(data, &updates);
  apply_health_data(data, &updates);
#endif

  watchface_dispatch(updates, data);
}
