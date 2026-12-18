#pragma once

#include <pebble.h>

#include "layout_style.h"

#define WATCHFACE_OUTOFRANGE_TEXT "---"
#define WATCHFACE_UNINITIALIZED_TEXT_COLOR GColorWhite
#define BOLT_POINT_COUNT 7
#define OVERLAPPING_TEXT_LAYER_COUNT 2

typedef GRect WatchfaceFrame;

typedef struct {
  WatchfaceFrame frame;
  GTextAlignment alignment;
  WatchfaceFontRole font_role;
  WatchfaceColorRole color_role;
  uint8_t context_width;
} WatchfaceTextSubstratum;

typedef WatchfaceTextSubstratum WatchfaceTextStratum;

typedef struct {
  WatchfaceFrame icon;
  WatchfaceTextSubstratum text;
} WatchfaceTextWithIconStratum;

typedef struct {
  WatchfaceFrame icon;
  WatchfaceTextSubstratum text;
  WatchfaceFrame progress;
} WatchfaceTextWithIconAndProgressStratum;

typedef struct {
  const ColorPalette* palette;
  FontBook fontbook;
} WatchfaceSurfaceStyle;

typedef struct {
  WatchfaceFrame track;
  WatchfaceFrame bolt;
  bool is_vertical;
} WatchfaceBatteryStratum;

typedef struct {
  GPath path;
  GPoint bolt_points[BOLT_POINT_COUNT];
  bool initialized;
} WatchfaceBolt;

typedef struct {
  WatchfaceSurfaceStyle style;
  WatchfaceTextStratum time;
  WatchfaceFrame horiz_rule;
  WatchfaceTextStratum date;
#ifdef PBL_HEALTH
  WatchfaceTextWithIconStratum bpm;
  WatchfaceTextWithIconAndProgressStratum steps;
#endif
  WatchfaceBatteryStratum battery;
  WatchfaceTextWithIconStratum climate;
  WatchfaceTextStratum location;
  WatchfaceFrame bt_icon;
} WatchfaceSurface;
