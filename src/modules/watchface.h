#pragma once
#include <pebble.h>

#include "layout_blueprints.h"
#include "settings.h"

#define WATCHFACE_EVENT_LOCATION_BUFFER_SIZE FULL_OR_COMPACT(39, 35)

typedef enum {
  WATCHFACE_DATA_NONE = 0,
  WATCHFACE_DATA_TEMP_UNIT = 1 << 0,
  WATCHFACE_DATA_TEMPERATURE = 1 << 1,
  WATCHFACE_DATA_WEATHER_CONDITION = 1 << 2,
  WATCHFACE_DATA_IS_DAY = 1 << 3,
  WATCHFACE_DATA_THEME = 1 << 4,
  WATCHFACE_DATA_TIME_TICK = 1 << 5,
  WATCHFACE_DATA_DATE_TICK = 1 << 6,
  WATCHFACE_DATA_BATTERY_EVENT = 1 << 7,
  WATCHFACE_DATA_LOCATION = 1 << 8,
  WATCHFACE_DATA_BLUETOOTH = 1 << 9,
  WATCHFACE_DATA_BATTERY_ORIENTATION = 1 << 10,
#ifdef PBL_HEALTH
  WATCHFACE_DATA_HEALTH_EVENT = 1 << 11,
  WATCHFACE_DATA_STEPS_GOAL = 1 << 12,
  WATCHFACE_DATA_ONESHOT_BPM = 1 << 13,
  WATCHFACE_DATA_ONESHOT_STEPS = 1 << 14,
#endif
} WatchfaceDataMask;

/* ============================================================
 * Watchface update flags & dispatch
 *
 * Required elements occupy the first SLOT_REQUIRED_COUNT slots.
 * The dispatch table follows UpdateSlotId.
 * ============================================================ */

typedef enum {
  SLOT_TIME,
  SLOT_DATE,
  SLOT_BATTERY,
  SLOT_CLIMATE,
  SLOT_LOCATION,
  SLOT_HORIZ_RULE,
  SLOT_REQUIRED_COUNT,

  SLOT_BLUETOOTH = SLOT_REQUIRED_COUNT,
#ifdef PBL_HEALTH
  SLOT_BPM,
  SLOT_STEPS,
#endif
  SLOT_COUNT,

  // Dispatch flags outside the slot table.
  SLOT_TEMP_UNIT = SLOT_COUNT,
  SLOT_ORIENTATION,
  SLOT_REPAINT,
} UpdateSlotId;

typedef struct {
  uint16_t raw;
} WFElementUpdateFlag;

#define MUST_HAVE_SLOTS ((uint16_t)((1u << SLOT_REQUIRED_COUNT) - 1u))

typedef WFElementUpdateFlag WFElementCreationFlag;

/* ---- SET / TEST / CLR: take an UpdateSlotId ---- */

#define WF_SLOT_BIT(slot) ((uint16_t)(1u << (slot)))
#define WF_SET(f, slot) ((f).raw |= WF_SLOT_BIT(slot))
#define WF_CLEAR(f, slot) ((f).raw &= (uint16_t)~WF_SLOT_BIT(slot))
#define WF_TEST(f, slot) (((f).raw >> (slot)) & 1u)
#define WF_SETALL(f) ((f).raw = (uint16_t)((1u << SLOT_COUNT) - 1u))
#define WF_RESET(f) ((f).raw = 0)

#ifdef PBL_HEALTH
enum { WATCHFACE_ONESHOT_MESSAGE_KEY_BPM = 10020, WATCHFACE_ONESHOT_MESSAGE_KEY_STEPS = 10021 };
#endif

// Runtime supplies an atomic climate update packet. `is_complete` reflects
// runtime-owned transport completeness; climate owns applying valid weather or
// clearing stale weather when the packet is incomplete or domain-invalid.
typedef struct {
  bool complete : 1;
  bool received : 1;
  int celsius_tenths;
  int weather_condition;
  int is_day;
} ClimateUpdate;

typedef struct {
  char name[WATCHFACE_EVENT_LOCATION_BUFFER_SIZE];
  bool received : 1;
} LocationUpdate;

typedef struct {
  const struct tm* local_time;
  bool is_24h;
} WatchfaceTickData;

typedef struct {
  WatchfaceDataMask received;
  WatchfaceDataMask parsed;

  int temp_unit;
  int theme;
  int steps_goal;
  int battery_orientation;
  bool settings_changed : 1;

  // Climate data
  int temperature_celsius_tenths;
  int weather_condition;
  int is_day;

  LocationUpdate pin;
  // Borrowed for synchronous dispatch. The parsed service-event flag identifies its type.
  void* event_context;
  ClimateUpdate current_climate;

#ifdef PBL_HEALTH
  int oneshot_bpm;
  int oneshot_steps;
#endif
} WatchfaceEventData;

// Create/destroy contract:
// `watchface` is a runtime module. Callers that invoke `watchface_create()` must
// also drive `watchface_destroy()` through normal window teardown, even when
// create returns false, because a failed create may leave partial module state
// that must be unwound. Calling create after a successful create is idempotent
// and returns true without rebuilding the active surface.
bool watchface_create(
    Window* window,
    const WatchfaceSettings* settings);
void watchface_destroy();
void watchface_dispatch(
    WFElementUpdateFlag updates,
    const WatchfaceEventData* data);
void watchface_apply_received_data(
    WatchfaceEventData* data,
    WatchfaceSettings* settings);
