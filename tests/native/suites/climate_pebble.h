#pragma once

#include <pebble.h>

// Additional SDK declarations needed to compile the watchface in the climate fixture.
#ifdef PBL_HEALTH
#define PBL_IF_HEALTH_ELSE(health_value, no_health_value) (health_value)
typedef enum {
  HealthEventSignificantUpdate,
  HealthEventHeartRateUpdate,
  HealthEventMovementUpdate,
  HealthEventSleepUpdate,
  HealthEventMetricAlert,
  HealthEventHRVUpdate,
} HealthEventType;
#else
#define PBL_IF_HEALTH_ELSE(health_value, no_health_value) (no_health_value)
#endif

enum { RESOURCE_ID_BT = RESOURCE_ID_FONT_LOCATION_17 + 1 };
typedef enum { GCompOpSet } GCompOp;

Layer* window_get_root_layer(const Window* window);
void window_set_background_color(
    Window* window,
    GColor color);
Layer* layer_create(GRect frame);
void layer_set_update_proc(
    Layer* layer,
    LayerUpdateProc update_proc);
void layer_add_child(
    Layer* parent,
    Layer* child);
void layer_set_hidden(
    Layer* layer,
    bool hidden);
void layer_set_frame(
    Layer* layer,
    GRect frame);
bool clock_is_24h_style(void);
void vibes_double_pulse(void);
GBitmap* gbitmap_create_with_resource(uint32_t resource_id);
void gbitmap_destroy(GBitmap* bitmap);
void graphics_context_set_compositing_mode(
    GContext* ctx,
    GCompOp mode);
