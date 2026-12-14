#include "watchface.h"

#include "battery.h"
#include "climate.h"
#include "date.h"
#include "layout_blueprints.h"
#include "time.h"
#include "watchface_chrome.h"
#include "watchface_layout.h"

#ifdef PBL_HEALTH
#include "bpm.h"
#include "steps.h"
#endif

/*
 * File invariants:
 *
 * - live WatchfaceSurface owner
 *   This file owns the active prepared surface, its runtime-visible style, and
 *   the lifecycle of watchface strata built from that surface.
 *
 * - watchface orchestration owner
 *   This file owns create/destroy order, repaint, and targeted refresh
 *   dispatch into feature modules.
 *
 * - consume resolved runtime inputs only
 *   This file may use already-resolved settings and refresh masks, but it must
 *   not interpret raw Pebble callbacks or AppMessage tuples.
 *
 * - no Pebble OS, transport, or persistence ownership
 *   Service subscription, AppMessage parsing, and settings load/save policy
 *   belong to ataglance.c and its Pebble-message adapter helpers.
 *
 * - no layout-calculation ownership
 *   Layout preparation, geometry calculation, and styling policy belong to the
 *   layout facade, architect, and stylist.
 *
 * - module refresh stays narrow
 *   Feature modules receive only the palette and runtime scalars they need, not
 *   the whole watchface surface or raw transport data.
 */

#define ARE_CUSTOM_FONTS_LOADED() ((s_surface.style.fontbook.custom_fonts_loaded_count) > 0)

static WatchfaceSurface s_surface = {0};
static uint8_t s_cached_battery_orientation = BATTERY_ORIENTATION_DEFAULT;

// Font lifecycle management
static bool s_fonts_initialized = false;
static Window* s_wf_window = NULL;
static const WatchfaceSettings* s_wf_settings = NULL;
static bool s_watchface_initialized = false;
static const WatchfaceUpdateMask WATCHFACE_UPDATE_ALL_STRATA =
    WATCHFACE_UPDATE_TIME | WATCHFACE_UPDATE_DATE | WATCHFACE_UPDATE_BATTERY |
    WATCHFACE_UPDATE_HORIZ_RULE | WATCHFACE_UPDATE_CLIMATE | WATCHFACE_UPDATE_LOCATION |
    WATCHFACE_UPDATE_TEMP_UNIT | WATCHFACE_UPDATE_BT_LAYOUT |
    PBL_IF_HEALTH_ELSE(WATCHFACE_UPDATE_HEALTH, WATCHFACE_UPDATE_NONE);

typedef enum {
  NO_STRATA_MASK = 0,
  DATE_STRATUM_MASK = 1 << 0,
  TIME_STRATUM_MASK = 1 << 1,
  HORIZ_RULE_STRATUM_MASK = 1 << 2,
  BATTERY_STRATUM_MASK = 1 << 3,
  CLIMATE_STRATUM_MASK = 1 << 4,
  BTICON_STRATUM_MASK = 1 << 5,
#ifdef PBL_HEALTH
  BPM_STRATUM_MASK = 1 << 6,
  STEPS_STRATUM_MASK = 1 << 7,
#endif
  LOCATION_STRATUM_MASK = 1 << 8,
} WatchfaceStratumMask;

static const WatchfaceStratumMask MUST_HAVE_STRATA_MASK =
    DATE_STRATUM_MASK | TIME_STRATUM_MASK | BATTERY_STRATUM_MASK | HORIZ_RULE_STRATUM_MASK |
    CLIMATE_STRATUM_MASK | LOCATION_STRATUM_MASK;

static WatchfaceStratumMask s_strata_created_mask = NO_STRATA_MASK;

// Function declarations
static void watchface_refresh(
    WatchfaceUpdateMask updates,
    const WatchfaceEventData* data);
static void watchface_load_and_apply_fonts(void);

static void watchface_load_and_apply_palette(
    SupportedTheme theme) {
  // Update the palette
  layout_watchface_update_palette(&(s_surface.style), theme);

  // set the background color according to palette
  if (s_surface.style.palette) {
    window_set_background_color(s_wf_window, s_surface.style.palette->background);
  }
}

static void watchface_load_and_apply_fonts() {
  if (!s_fonts_initialized) {
    s_fonts_initialized = layout_watchface_initialize_fonts(&s_surface.style.fontbook);

    if (s_fonts_initialized && !ARE_CUSTOM_FONTS_LOADED()) {
      layout_watchface_load_custom_fonts(&s_surface.style.fontbook);
    }
  }
}

// Lifecycle Ownership responsibility
bool watchface_create(
    Window* window,
    const WatchfaceSettings* settings) {
  if (s_watchface_initialized) {
    return true;
  }

  // At this point, we have confirmed that s_watchface_initialized is false.
  // This in-function boolean is going to track whether all modules are initialized.
  // Wait until the end to set s_watchface_initialized to the final value of this bool.
  bool success = true;
  if (success && !(window && settings)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Cannot create watchface without watchface inputs");
    success = false;
  }

  Layer* root = NULL;
  if (success) {
    s_wf_window = window;
    s_wf_settings = settings;
    s_cached_battery_orientation = settings->battery_orientation;

    root = window_get_root_layer(window);
  }

  if (success && !root) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Main window root layer is NULL");
    success = false;
  }

  if (success) {
    s_strata_created_mask = NO_STRATA_MASK;

    GRect bounds = layer_get_bounds(root);
    if (!layout_watchface_prepare(
            bounds.size.w,
            bounds.size.h,
            (s_cached_battery_orientation == BATTERY_ORIENTATION_VERTICAL),
            &s_surface)) {
      APP_LOG(APP_LOG_LEVEL_ERROR, "Watchface layout initialization failed");
      success = false;
    }
  }
  bool created = false;
  if (success) {
    SupportedTheme theme = s_wf_settings->theme;
    // Load & Apply Theme -> at startup, if the user has chosen a scheduled theme switch,
    // we do not have data to conclude whether it is night or day. Therefore,
    // I'm making a product decision to start with the light theme for maximum readability
    // until we get the first weather packet which will establish day or night.
    // Once we have data, we will honor the user's preference and select the right theme.
    // If this decision changes, update is_day's default / init value in `climate.c`.
    theme = is_theme_mixed(theme) ? (theme & LIGHT_THEME_MASK) : theme;
    watchface_load_and_apply_palette(theme);

    // Load & Apply Fonts (one-time activity for every launch)
    watchface_load_and_apply_fonts();

    created = date_module_create(
        root,
        &s_surface.date,
        s_surface.style.fontbook.chosen_fonts[s_surface.date.font_role]);
    s_strata_created_mask |= (created) ? DATE_STRATUM_MASK : 0;

    created = time_module_create(
        root,
        &s_surface.time,
        s_surface.style.fontbook.chosen_fonts[s_surface.time.font_role]);
    s_strata_created_mask |= created ? TIME_STRATUM_MASK : 0;

    created = battery_module_create(root, &s_surface.battery);
    s_strata_created_mask |= (created) ? BATTERY_STRATUM_MASK : 0;

    created = climate_module_create(
        root,
        &s_surface.climate.text,
        &s_surface.climate.icon,
        s_surface.style.fontbook.chosen_fonts[s_surface.climate.text.font_role]);
    s_strata_created_mask |= created ? CLIMATE_STRATUM_MASK : 0;

    created = watchface_chrome_create_location(
        root,
        &s_surface.location,
        s_surface.style.fontbook.chosen_fonts[s_surface.location.font_role]);
    s_strata_created_mask |= created ? LOCATION_STRATUM_MASK : 0;

    created = watchface_chrome_create_horiz_rule(root, &s_surface.horiz_rule);
    s_strata_created_mask |= created ? HORIZ_RULE_STRATUM_MASK : 0;

    if ((s_strata_created_mask & MUST_HAVE_STRATA_MASK) != MUST_HAVE_STRATA_MASK) {
      APP_LOG(APP_LOG_LEVEL_ERROR, "Watchface must-initialize controls failed");
      success = false;
    }
  }

  s_watchface_initialized = success;

  if (s_watchface_initialized) {
    created = watchface_chrome_create_bt(root, &s_surface.bt_icon);
    s_strata_created_mask |= created ? BTICON_STRATUM_MASK : 0;
#ifdef PBL_HEALTH
    created = bpm_module_create(
        root,
        &s_surface.bpm.text,
        &s_surface.bpm.icon,
        s_surface.style.fontbook.chosen_fonts[s_surface.bpm.text.font_role]);
    s_strata_created_mask |= (created) ? BPM_STRATUM_MASK : 0;

    created = steps_module_create(
        root,
        &s_surface.steps.text,
        &s_surface.steps.icon,
        &s_surface.steps.progress,
        s_surface.style.fontbook.chosen_fonts[s_surface.steps.text.font_role]);
    s_strata_created_mask |= (created) ? STEPS_STRATUM_MASK : 0;
#endif
  }

  if (s_watchface_initialized) {
    WatchfaceEventData data = {0};
    watchface_refresh(WATCHFACE_UPDATE_ALL_STRATA, &data);
  }
  return s_watchface_initialized;
}

void watchface_destroy() {
  // Failed create can leave partial module state before initialization completes.
  date_module_destroy();
  s_strata_created_mask &= ~DATE_STRATUM_MASK;

  time_module_destroy();
  s_strata_created_mask &= ~TIME_STRATUM_MASK;

  battery_module_destroy();
  s_strata_created_mask &= ~BATTERY_STRATUM_MASK;

  climate_module_destroy();
  s_strata_created_mask &= ~CLIMATE_STRATUM_MASK;

  watchface_chrome_destroy();
  s_strata_created_mask &= ~(LOCATION_STRATUM_MASK | HORIZ_RULE_STRATUM_MASK | BTICON_STRATUM_MASK);

#ifdef PBL_HEALTH
  if (s_strata_created_mask & BPM_STRATUM_MASK) {
    bpm_module_destroy();
    s_strata_created_mask &= ~BPM_STRATUM_MASK;
  }
  if (s_strata_created_mask & STEPS_STRATUM_MASK) {
    steps_module_destroy();
    s_strata_created_mask &= ~STEPS_STRATUM_MASK;
  }
  // End Health Capability check
#endif

  if (ARE_CUSTOM_FONTS_LOADED()) {
    layout_watchface_unload_custom_fonts(&s_surface.style.fontbook);
  }

  s_strata_created_mask = (uint8_t)NO_STRATA_MASK;
  s_cached_battery_orientation = BATTERY_ORIENTATION_DEFAULT;
  s_wf_settings = NULL;
  s_wf_window = NULL;
  s_fonts_initialized = false;
  s_watchface_initialized = false;

  // Zero out the watchface surface which will wipe everything else out
  memset(&s_surface, 0, sizeof(s_surface));
}

// If a relayout is needed, this function *will* mark additional elements to be updated
// The watchface delegates update type and extent to modules vs. deciding unilaterally
static void watchface_maybe_relayout(
    WatchfaceUpdateMask* refresh) {
  if (!s_wf_window || !s_wf_settings || !refresh) {
    return;
  }

  if (s_cached_battery_orientation != s_wf_settings->battery_orientation) {
    s_cached_battery_orientation = s_wf_settings->battery_orientation;
    s_surface.battery.is_vertical = (s_cached_battery_orientation == BATTERY_ORIENTATION_VERTICAL);
    relayout_battery_bolt_bticon(&s_surface);
    *refresh |= WATCHFACE_UPDATE_BATTERY | WATCHFACE_UPDATE_BT_LAYOUT | WATCHFACE_UPDATE_HORIZ_RULE;
    *refresh &= ~WATCHFACE_UPDATE_BATTERY_ORIENTATION;
  }
}

static void watchface_refresh(
    WatchfaceUpdateMask updates,
    const WatchfaceEventData* data) {
  if (!s_wf_window || !s_wf_settings || updates == WATCHFACE_UPDATE_NONE || !data) {
    return;
  }

  // Treat s_strata_created_mask as the sole source of truth for stratum creation success.
  // Using any other mask will create a hidden dependency / source of drift
  if ((updates & WATCHFACE_UPDATE_DATE) && (s_strata_created_mask & DATE_STRATUM_MASK)) {
    date_module_refresh(s_surface.style.palette);
  }
  if ((updates & WATCHFACE_UPDATE_TIME) && (s_strata_created_mask & TIME_STRATUM_MASK)) {
    time_module_refresh(s_surface.style.palette, clock_is_24h_style());
  }
  if ((updates & WATCHFACE_UPDATE_BATTERY) && (s_strata_created_mask & BATTERY_STRATUM_MASK)) {
    battery_module_refresh(s_surface.style.palette, &s_surface.battery, data->event_context);
  }
  if ((updates & (WATCHFACE_UPDATE_CLIMATE | WATCHFACE_UPDATE_TEMP_UNIT)) &&
      (s_strata_created_mask & CLIMATE_STRATUM_MASK)) {
    climate_module_refresh_climate(s_surface.style.palette, s_wf_settings->temp_unit);
  }
  if ((updates & WATCHFACE_UPDATE_LOCATION) && (s_strata_created_mask & LOCATION_STRATUM_MASK)) {
    watchface_chrome_refresh_location(s_surface.style.palette);
  }

  if ((updates & WATCHFACE_UPDATE_HORIZ_RULE) &&
      (s_strata_created_mask & HORIZ_RULE_STRATUM_MASK)) {
    watchface_chrome_refresh_horiz_rule(s_surface.style.palette, s_surface.battery.is_vertical);
  }

  if ((updates & WATCHFACE_UPDATE_BT_LAYOUT) && (s_strata_created_mask & BTICON_STRATUM_MASK)) {
    watchface_chrome_refresh_bt(s_surface.style.palette, &s_surface.bt_icon);
  }

#ifdef PBL_HEALTH
  if ((updates & WATCHFACE_UPDATE_HEALTH)) {
    // Which value should be updated?
    HealthEventType* type_ptr = ((HealthEventType*)data->event_context);
    HealthEventType type = (type_ptr) ? *type_ptr : HealthEventSignificantUpdate;
    bool update_bpm = false;
    bool update_steps = false;

    switch (type) {
      case HealthEventSignificantUpdate:
        update_bpm = update_steps = true;
        break;
      case HealthEventHeartRateUpdate:
        update_bpm = true;
        break;
      case HealthEventMovementUpdate:
        update_steps = true;
        break;
      case HealthEventSleepUpdate:
      case HealthEventMetricAlert:
      case HealthEventHRVUpdate:
      default:
        break;
    }
    if (update_bpm && (s_strata_created_mask & BPM_STRATUM_MASK)) {
      bpm_module_refresh(s_surface.style.palette);
    }

    if (update_steps && (s_strata_created_mask & STEPS_STRATUM_MASK)) {
      steps_module_refresh(s_surface.style.palette, s_wf_settings->steps_goal);
    }
  }
#endif
}

void watchface_action_updates(
    WatchfaceUpdateMask refresh,
    const WatchfaceEventData* data) {
  if (!s_wf_settings || !data) {
    return;
  }

  // All data has been applied, Two things to do if we have a mixed_mode theme:
  // 1. As an interim fix, update climate to check whether a switch event has occurred
  // 2. If switched, update the theme to be loaded
  SupportedTheme theme = s_wf_settings->theme;
  // Cache the is_day value
  bool is_day = climate_module_get_is_day();

  if (refresh & WATCHFACE_UPDATE_CLIMATE) {
    climate_module_update_climate(&data->current_climate);
  }
  if (refresh & WATCHFACE_UPDATE_LOCATION) {
    watchface_chrome_update_location(&data->pin);
  }
  if ((refresh & WATCHFACE_UPDATE_BLUETOOTH) && (s_strata_created_mask & BTICON_STRATUM_MASK)) {
    watchface_chrome_update_bt_connection();
  }

  // New theme has been captured; now, is it a mixed theme?
  if (is_theme_mixed(theme)) {
    // Check if `is_day` has changed
    if (is_day != climate_module_get_is_day()) {
      // We need to repaint => switch is needed
      refresh |= WATCHFACE_REPAINT;
      is_day = !is_day;
    }
    // If theme has changed, WATCHFACE_REPAINT has already been set in `apply_settings_data`
    // Figure out the theme to display based on whether it is day or night
    theme = (is_day) ? theme & LIGHT_THEME_MASK : theme & DARK_THEME_MASK;
  }

  if (refresh & WATCHFACE_UPDATE_BATTERY_ORIENTATION) {
    // If a relayout is needed, this function should mark elements to be reset and redrawn
    watchface_maybe_relayout(&refresh);
  }

  if (refresh & WATCHFACE_REPAINT) {
    watchface_load_and_apply_palette(theme);
    refresh = WATCHFACE_UPDATE_ALL_STRATA;
  }

  if (refresh != WATCHFACE_UPDATE_NONE) {
    watchface_refresh(refresh, data);
  }
}
