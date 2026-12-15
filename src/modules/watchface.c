#include "watchface.h"

#include "battery.h"
#include "climate.h"
#include "date.h"
#include "layout_blueprints.h"
#include "time.h"
#include "watchface_chrome.h"
#include "watchface_dispatcher.h"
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

#define ARE_CUSTOM_FONTS_LOADED (s_surface.style.fontbook.deduped_custom_fonts[0] != NULL)

static WatchfaceSurface s_surface = {0};

// Font lifecycle management
static bool s_fonts_initialized = false;
static Window* s_wf_window = NULL;
static const WatchfaceSettings* s_wf_settings = NULL;

static WFElementCreationFlag s_created;

// Function declarations
static void watchface_load_and_apply_fonts();

static void watchface_load_and_apply_palette(
    SupportedTheme theme) {
  // Update the palette
  layout_watchface_update_palette(&(s_surface.style), theme);

  // set the background color according to palette
  if (s_surface.style.palette) {
    watchface_chrome_set_palette(s_surface.style.palette);
    window_set_background_color(s_wf_window, s_surface.style.palette->background);
  }
}

static void watchface_load_and_apply_fonts() {
  if (!s_fonts_initialized) {
    s_fonts_initialized = layout_watchface_initialize_fonts(&s_surface.style.fontbook);

    if (s_fonts_initialized && !ARE_CUSTOM_FONTS_LOADED) {
      layout_watchface_load_custom_fonts(&s_surface.style.fontbook);
    }
  }
}

// Lifecycle Ownership responsibility
bool watchface_create(
    Window* window,
    const WatchfaceSettings* settings) {
  if (MUST_HAVE_SLOTS == (s_created.raw & MUST_HAVE_SLOTS)) {
    return true;
  }

  bool success = true;
  if (success && !(window && settings)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Cannot create watchface without watchface inputs");
    success = false;
  }

  Layer* root = NULL;
  if (success) {
    s_wf_window = window;
    s_wf_settings = settings;

    root = window_get_root_layer(window);
  }

  if (success && !root) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Main window root layer is NULL");
    success = false;
  }

  if (success) {
    WF_RESET(s_created);

    GRect bounds = layer_get_bounds(root);
    if (!layout_watchface_prepare(
            bounds.size.w,
            bounds.size.h,
            (BATTERY_ORIENTATION_VERTICAL == s_wf_settings->battery_orientation),
            &s_surface)) {
      APP_LOG(APP_LOG_LEVEL_ERROR, "Watchface layout initialization failed");
      success = false;
    }
  }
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

    if (date_module_create(
            root,
            &s_surface.date,
            s_surface.style.fontbook.display_fonts[s_surface.date.font_role])) {
      WF_SET(s_created, SLOT_DATE);
    }

    if (time_module_create(
            root,
            &s_surface.time,
            s_surface.style.fontbook.display_fonts[s_surface.time.font_role])) {
      WF_SET(s_created, SLOT_TIME);
    }

    if (battery_module_create(root, &s_surface.battery)) {
      WF_SET(s_created, SLOT_BATTERY);
    }

    if (climate_module_create(
            root,
            &s_surface.climate.text,
            &s_surface.climate.icon,
            s_surface.style.fontbook.display_fonts[s_surface.climate.text.font_role])) {
      WF_SET(s_created, SLOT_CLIMATE);
    }

    if (watchface_chrome_create_location(
            root,
            &s_surface.location,
            s_surface.style.fontbook.display_fonts[s_surface.location.font_role])) {
      WF_SET(s_created, SLOT_LOCATION);
    }

    if (watchface_chrome_create_horiz_rule(root, &s_surface.horiz_rule)) {
      WF_SET(s_created, SLOT_HORIZ_RULE);
    }
  }

  if (!success) {
    return false;
  }
  if (!(MUST_HAVE_SLOTS == (s_created.raw & MUST_HAVE_SLOTS))) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Watchface must-initialize controls failed");
    return false;
  }

  if (watchface_chrome_create_bt(root, &s_surface.bt_icon)) {
    WF_SET(s_created, SLOT_BLUETOOTH);
  }
#ifdef PBL_HEALTH
  if (bpm_module_create(
          root,
          &s_surface.bpm.text,
          &s_surface.bpm.icon,
          s_surface.style.fontbook.display_fonts[s_surface.bpm.text.font_role])) {
    WF_SET(s_created, SLOT_BPM);
  }

  if (steps_module_create(
          root,
          &s_surface.steps.text,
          &s_surface.steps.icon,
          &s_surface.steps.progress,
          s_surface.style.fontbook.display_fonts[s_surface.steps.text.font_role])) {
    WF_SET(s_created, SLOT_STEPS);
  }
#endif

  watchface_refresh(s_created, s_created, &s_surface, s_wf_settings);
  return true;
}

void watchface_destroy() {
  // Failed create can leave partial module state before initialization completes.
  date_module_destroy();
  time_module_destroy();
  battery_module_destroy();
  climate_module_destroy();
  watchface_chrome_destroy();

#ifdef PBL_HEALTH
  if (WF_TEST(s_created, SLOT_BPM)) {
    bpm_module_destroy();
  }
  if (WF_TEST(s_created, SLOT_STEPS)) {
    steps_module_destroy();
  }
  // End Health Capability check
#endif

  if (ARE_CUSTOM_FONTS_LOADED) {
    layout_watchface_unload_custom_fonts(&s_surface.style.fontbook);
  }

  WF_RESET(s_created);
  s_wf_settings = NULL;
  s_wf_window = NULL;
  s_fonts_initialized = false;

  // Zero out the watchface surface which will wipe everything else out
  memset(&s_surface, 0, sizeof(s_surface));
}

// If a relayout is needed, this function *will* mark additional elements to be updated
// The watchface delegates update type and extent to modules vs. deciding unilaterally
static void watchface_maybe_relayout(
    WFElementUpdateFlag* refresh) {
  if (!s_wf_window || !s_wf_settings || !refresh) {
    return;
  }

  bool should_be_vert = (BATTERY_ORIENTATION_VERTICAL == s_wf_settings->battery_orientation);
  if (s_surface.battery.is_vertical != should_be_vert) {
    s_surface.battery.is_vertical = should_be_vert;
    relayout_battery(&s_surface);
    WF_SET(*refresh, SLOT_BATTERY);
    WF_SET(*refresh, SLOT_HORIZ_RULE);
  }
}

void watchface_dispatch(
    WFElementUpdateFlag updates,
    const WatchfaceEventData* data) {
  if (!(MUST_HAVE_SLOTS == (s_created.raw & MUST_HAVE_SLOTS)) || !updates.raw || !data) {
    return;
  }

  const bool was_day = climate_module_get_is_day();
  watchface_dispatch_updates(updates, s_created, data);

  if (WF_TEST(updates, SLOT_TEMP_UNIT)) {
    WF_SET(updates, SLOT_CLIMATE);
    WF_CLEAR(updates, SLOT_TEMP_UNIT);
  }

  SupportedTheme theme = s_wf_settings->theme;
  const bool is_day = climate_module_get_is_day();
  if (is_theme_mixed(theme)) {
    if (was_day != is_day) {
      WF_SET(updates, SLOT_REPAINT);
    }
    theme &= is_day ? LIGHT_THEME_MASK : DARK_THEME_MASK;
  }

  if (WF_TEST(updates, SLOT_ORIENTATION)) {
    watchface_maybe_relayout(&updates);
  }
  if (WF_TEST(updates, SLOT_REPAINT)) {
    watchface_load_and_apply_palette(theme);
    WF_SETALL(updates);
  }

  watchface_refresh(updates, s_created, &s_surface, s_wf_settings);
}
