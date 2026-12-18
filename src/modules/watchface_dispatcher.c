#include "watchface_dispatcher.h"

#include "battery.h"
#include "climate.h"
#include "date.h"
#include "time.h"
#include "watchface_chrome.h"

#ifdef PBL_HEALTH
#include "bpm.h"
#include "steps.h"
#endif

typedef struct {
  const WatchfaceSurface* surface;
  const WatchfaceSettings* settings;
} WatchfaceView;

typedef struct {
  void (*update)();
  void (*refresh)();
} WatchfaceSlot;

static WatchfaceEventData* s_update_context = NULL;
static WatchfaceView s_refresh_view = {0};

static void update_time() {
  WatchfaceTickData* tick = s_update_context->event_context;
  if (!tick) {
    const time_t now = time(NULL);
    time_module_update(localtime(&now), clock_is_24h_style());
  } else {
    time_module_update(tick->local_time, tick->is_24h);
  }
}

static void update_date() {
  WatchfaceTickData* tick = s_update_context->event_context;
  if (!tick) {
    const time_t now = time(NULL);
    date_module_update(localtime(&now));
  } else {
    date_module_update(tick->local_time);
  }
}

static void update_battery() { battery_module_update(s_update_context->event_context); }

static void update_climate() { climate_module_update_climate(&s_update_context->current_climate); }

static void update_location() { watchface_chrome_update_location(&s_update_context->pin); }

static void update_bluetooth() {
  const bool* connected = s_update_context->event_context;
  if (connected) {
    watchface_chrome_update_bt_connection(*connected);
  }
}

static void refresh_time() { time_module_refresh(s_refresh_view.surface->style.palette); }

static void refresh_date() { date_module_refresh(s_refresh_view.surface->style.palette); }

static void refresh_battery() {
  battery_module_refresh(s_refresh_view.surface->style.palette, &s_refresh_view.surface->battery);
}

static void refresh_climate() {
  climate_module_refresh_climate(
      s_refresh_view.surface->style.palette,
      s_refresh_view.settings->temp_unit);
}

static void refresh_location() { watchface_chrome_refresh_location(); }

static void refresh_horiz_rule() {
  watchface_chrome_refresh_horiz_rule(s_refresh_view.surface->battery.is_vertical);
}

static void refresh_bluetooth() { watchface_chrome_refresh_bt(); }

#ifdef PBL_HEALTH
static void refresh_bpm() { bpm_module_refresh(s_refresh_view.surface->style.palette); }

static void refresh_steps() {
  steps_module_refresh(s_refresh_view.surface->style.palette, s_refresh_view.settings->steps_goal);
}
#endif

/*
 * watchface_dispatch_updates() sets s_update_context for selected
 * update handlers. watchface_refresh() sets s_refresh_view for selected
 * refresh handlers. Slot handlers run synchronously in each pass.
 *
 * Static storage keeps this context off the stack on RAM-constrained
 * watches. Pebble's app event loop runs one event callback at a time.
 * Slot handlers must never re-enter dispatch, so each pass finishes
 * before another pass can overwrite its context.
 */
static const WatchfaceSlot s_slots[SLOT_COUNT] = {
    [SLOT_TIME] = {.update = update_time, .refresh = refresh_time},
    [SLOT_DATE] = {.update = update_date, .refresh = refresh_date},
    [SLOT_BATTERY] = {.update = update_battery, .refresh = refresh_battery},
    [SLOT_CLIMATE] = {.update = update_climate, .refresh = refresh_climate},
    [SLOT_LOCATION] = {.update = update_location, .refresh = refresh_location},
    [SLOT_HORIZ_RULE] = {.refresh = refresh_horiz_rule},
    [SLOT_BLUETOOTH] = {.update = update_bluetooth, .refresh = refresh_bluetooth},
#ifdef PBL_HEALTH
    [SLOT_BPM] = {.refresh = refresh_bpm},
    [SLOT_STEPS] = {.refresh = refresh_steps},
#endif
};

void watchface_dispatch_updates(
    WFElementUpdateFlag updates,
    WFElementCreationFlag created,
    const WatchfaceEventData* data) {
  updates.raw &= created.raw;
  s_update_context = (WatchfaceEventData*)data;
  for (UpdateSlotId slot = SLOT_TIME; slot < SLOT_COUNT; ++slot) {
    if (WF_TEST(updates, slot) && s_slots[slot].update) {
      s_slots[slot].update();
    }
  }
}

void watchface_refresh(
    WFElementUpdateFlag updates,
    WFElementCreationFlag created,
    const WatchfaceSurface* surface,
    const WatchfaceSettings* settings) {
  s_refresh_view = (WatchfaceView){.surface = surface, .settings = settings};
  updates.raw &= created.raw;
  for (UpdateSlotId slot = SLOT_TIME; slot < SLOT_COUNT; ++slot) {
    if (WF_TEST(updates, slot) && s_slots[slot].refresh) {
      s_slots[slot].refresh();
    }
  }
}
