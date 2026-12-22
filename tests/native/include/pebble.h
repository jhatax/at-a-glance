#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

typedef struct {
  uint8_t argb;
} GColor;

#define ARRAY_LENGTH(array) (sizeof(array) / sizeof((array)[0]))

typedef enum {
  TUPLE_BYTE_ARRAY = 0,
  TUPLE_CSTRING = 1,
  TUPLE_UINT = 2,
  TUPLE_INT = 3,
} TupleType;

// Match the SDK's serialized tuple layout, including inline variable-length data.
typedef struct __attribute__((__packed__)) {
  uint32_t key;
  TupleType type : 8;
  uint16_t length;
  // The serialized value starts at byte seven, without native alignment.
  union __attribute__((__packed__)) {
    uint8_t data[0];
    char cstring[0];
    uint8_t uint8;
    uint16_t uint16;
    uint32_t uint32;
    int8_t int8;
    int16_t int16;
    int32_t int32;
  } value[];
} Tuple;

_Static_assert(
    sizeof(Tuple) == 7,
    "Pebble tuple header is seven bytes");
_Static_assert(
    offsetof(
        Tuple,
        value) == 7,
    "Tuple payload follows the packed header");

typedef struct DictionaryIterator DictionaryIterator;
typedef struct Window Window;

Tuple* dict_find(
    const DictionaryIterator* iter,
    const uint32_t key);

typedef int32_t status_t;

bool persist_exists(uint32_t key);
int persist_get_size(uint32_t key);
int persist_read_data(
    uint32_t key,
    void* buffer,
    size_t buffer_size);
int persist_write_data(
    uint32_t key,
    const void* data,
    size_t size);
status_t persist_delete(uint32_t key);

// Manifest-backed keys used by the parser and communications handler.
enum {
  MESSAGE_KEY_TEMP_UNIT = 10001,
  MESSAGE_KEY_TEMPERATURE = 10002,
  MESSAGE_KEY_WEATHER_CONDITION = 10003,
  MESSAGE_KEY_IS_DAY = 10004,
  MESSAGE_KEY_THEME = 10005,
  MESSAGE_KEY_STEPS_GOAL = 10006,
  MESSAGE_KEY_MAYBE_CURRENT_LOCATION = 10009,
  MESSAGE_KEY_SYNC = 10010,
  MESSAGE_KEY_BATTERY_ORIENTATION = 10011,
  MESSAGE_KEY_LIGHT_THEME = 10012,
  MESSAGE_KEY_DARK_THEME = 10013,
  MESSAGE_KEY_THEME_MIXED = 10014,
};

// Evaluate log arguments so warning checks match the production build.
#define APP_LOG(...) test_app_log(__VA_ARGS__)
enum { APP_LOG_LEVEL_INFO, APP_LOG_LEVEL_WARNING, APP_LOG_LEVEL_ERROR, APP_LOG_LEVEL_DEBUG };
void test_app_log(
    int level,
    const char* format,
    ...);

#define GColorClear ((GColor){.argb = 0})
#define GColorBlack ((GColor){.argb = 0xC0})
#define GColorBlue ((GColor){.argb = 0xC3})
#define GColorOxfordBlue ((GColor){.argb = 0xC6})
#define GColorDarkGray ((GColor){.argb = 0xD5})
#define GColorElectricBlue ((GColor){.argb = 0xDF})
#define GColorWindsorTan ((GColor){.argb = 0xE4})
#define GColorLightGray ((GColor){.argb = 0xEA})
#define GColorBabyBlueEyes ((GColor){.argb = 0xEB})
#define GColorChromeYellow ((GColor){.argb = 0xF8})
#define GColorCeleste ((GColor){.argb = 0xEF})
#define GColorWhite ((GColor){.argb = 0xFF})

#ifdef PBL_COLOR
#define PBL_IF_COLOR_ELSE(color_value, monochrome_value) (color_value)
#else
#define PBL_IF_COLOR_ELSE(color_value, monochrome_value) (monochrome_value)
#endif

#ifndef PBL_DISPLAY_WIDTH
#define PBL_DISPLAY_WIDTH 144
#endif
#ifndef PBL_DISPLAY_HEIGHT
#define PBL_DISPLAY_HEIGHT 168
#endif

typedef struct {
  int16_t x;
  int16_t y;
} GPoint;

typedef struct {
  int16_t w;
  int16_t h;
} GSize;

typedef struct {
  GPoint origin;
  GSize size;
} GRect;

#define GPoint(x_value, y_value) ((GPoint){.x = (x_value), .y = (y_value)})
#define GRect(x_value, y_value, w_value, h_value) \
  ((GRect){.origin = GPoint((x_value), (y_value)), .size = (GSize){.w = (w_value), .h = (h_value)}})

#ifdef PBL_ROUND
#define PBL_IF_ROUND_ELSE(round_value, rectangular_value) (round_value)
#define PBL_IF_RECT_ELSE(rectangular_value, round_value) (round_value)
#else
#define PBL_IF_ROUND_ELSE(round_value, rectangular_value) (rectangular_value)
#define PBL_IF_RECT_ELSE(rectangular_value, round_value) (rectangular_value)
#endif

typedef enum { GTextAlignmentLeft, GTextAlignmentCenter, GTextAlignmentRight } GTextAlignment;
typedef struct Layer Layer;
typedef struct TextLayer TextLayer;
typedef struct GContext GContext;
typedef struct GBitmap GBitmap;
typedef void (*LayerUpdateProc)(
    Layer* layer,
    GContext* ctx);
typedef enum { GCornerNone } GCornerMask;
typedef enum { GCompOpSet } GCompOp;
void text_layer_destroy(TextLayer* layer);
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
void layer_destroy(Layer* layer);
void layer_mark_dirty(Layer* layer);
GRect layer_get_bounds(Layer* layer);
void graphics_context_set_fill_color(
    GContext* ctx,
    GColor color);
void graphics_context_set_compositing_mode(
    GContext* ctx,
    GCompOp mode);
void graphics_fill_rect(
    GContext* ctx,
    GRect rect,
    uint16_t radius,
    GCornerMask corners);

typedef struct {
  uint32_t num_points;
  GPoint* points;
  int32_t rotation;
  GPoint offset;
} GPath;
typedef struct {
  int16_t top, right, bottom, left;
} GEdgeInsets;
#define GEdgeInsets(value) ((GEdgeInsets){value, value, value, value})
GRect grect_inset(
    GRect rect,
    GEdgeInsets insets);

typedef struct AppTimer AppTimer;
typedef void (*AppTimerCallback)(void* data);
AppTimer* app_timer_register(
    uint32_t timeout_ms,
    AppTimerCallback callback,
    void* data);
void app_timer_cancel(AppTimer* timer);

typedef enum {
  APP_MSG_OK = 0,
  APP_MSG_SEND_TIMEOUT = 1 << 1,
  APP_MSG_NOT_CONNECTED = 1 << 3,
  APP_MSG_BUSY = 1 << 6,
} AppMessageResult;
typedef enum { DICT_OK = 0, DICT_NOT_ENOUGH_STORAGE = 1 << 1 } DictionaryResult;
#define APP_MESSAGE_INBOX_SIZE_MINIMUM 124
#define APP_MESSAGE_OUTBOX_SIZE_MINIMUM 636
// Host size_t is wider than Pebble's 32-bit varargs. Convert each size explicitly.
#define dict_calc_buffer_size(count, ...) \
  test_dict_calc_buffer_size(count, (const uint32_t[]){__VA_ARGS__})
uint32_t test_dict_calc_buffer_size(
    uint32_t tuple_count,
    const uint32_t* sizes);
DictionaryResult dict_write_uint8(
    DictionaryIterator* iter,
    uint32_t key,
    uint8_t value);
DictionaryResult dict_write_int8(
    DictionaryIterator* iter,
    uint32_t key,
    int8_t value);
DictionaryResult dict_write_uint32(
    DictionaryIterator* iter,
    uint32_t key,
    uint32_t value);
void* app_message_set_context(void* context);
void* app_message_get_context(void);
AppMessageResult app_message_open(
    uint32_t inbox_size,
    uint32_t outbox_size);
AppMessageResult app_message_outbox_begin(DictionaryIterator** iterator);
AppMessageResult app_message_outbox_send(void);
bool connection_service_peek_pebble_app_connection(void);
bool clock_is_24h_style(void);
void vibes_double_pulse(void);

typedef struct {
  uint8_t charge_percent;
  bool is_charging;
  bool is_plugged;
} BatteryChargeState;

#ifdef PBL_HEALTH
typedef enum {
  HealthEventSignificantUpdate,
  HealthEventHeartRateUpdate,
  HealthEventMovementUpdate,
  HealthEventSleepUpdate,
  HealthEventMetricAlert,
  HealthEventHRVUpdate,
} HealthEventType;
#endif

typedef void* GFont;
typedef uint32_t ResHandle;

#define FONT_KEY_BITHAM_42_MEDIUM_NUMBERS "RESOURCE_ID_FONT_BITHAM_42_MEDIUM_NUMBERS"
#define FONT_KEY_GOTHIC_14 "RESOURCE_ID_FONT_GOTHIC_14"
#define FONT_KEY_GOTHIC_14_BOLD "RESOURCE_ID_FONT_GOTHIC_14_BOLD"
#define FONT_KEY_GOTHIC_18 "RESOURCE_ID_FONT_GOTHIC_18"
#define FONT_KEY_GOTHIC_18_BOLD "RESOURCE_ID_FONT_GOTHIC_18_BOLD"
#define FONT_KEY_GOTHIC_24_BOLD "RESOURCE_ID_FONT_GOTHIC_24_BOLD"
#define FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM "RESOURCE_ID_FONT_LECO_60_BOLD_NUMBERS_AM_PM"
#define FONT_KEY_LECO_60_NUMBERS_AM_PM "RESOURCE_ID_FONT_LECO_60_NUMBERS_AM_PM"

enum {
  RESOURCE_ID_FONT_TIME_44 = 1,
  RESOURCE_ID_FONT_TIME_64,
  RESOURCE_ID_FONT_TIME_72,
  RESOURCE_ID_FONT_TEXT_14,
  RESOURCE_ID_FONT_TEXT_18,
  RESOURCE_ID_FONT_TEXT_20,
  RESOURCE_ID_BT,
};

GBitmap* gbitmap_create_with_resource(uint32_t resource_id);
void gbitmap_destroy(GBitmap* bitmap);
GFont fonts_get_system_font(const char* font_key);
ResHandle resource_get_handle(uint32_t resource_id);
GFont fonts_load_custom_font(ResHandle handle);
void fonts_unload_custom_font(GFont font);
