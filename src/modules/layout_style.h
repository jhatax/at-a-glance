#pragma once
#include <pebble.h>

typedef enum {
  THEME_B_ON_W = 1 << 0,
  THEME_W_ON_B = 1 << 2,
  THEME_MIXED_BW_WB = THEME_B_ON_W | THEME_W_ON_B,
#ifdef PBL_COLOR
  THEME_CELESTE = 1 << 1,
  THEME_OXFORD = 1 << 3,
  THEME_MIXED_BW_OX = THEME_B_ON_W | THEME_OXFORD,
  THEME_MIXED_CEL_WB = THEME_CELESTE | THEME_W_ON_B,
  THEME_MIXED_CEL_OX = THEME_CELESTE | THEME_OXFORD,
#endif
  THEME_DEFAULT = THEME_B_ON_W,
  LIGHT_THEME_MASK = THEME_B_ON_W | PBL_IF_COLOR_ELSE(THEME_CELESTE, 0),
  DARK_THEME_MASK = THEME_W_ON_B | PBL_IF_COLOR_ELSE(THEME_OXFORD, 0),
} SupportedTheme;

typedef enum {
  WATCHFACE_FONT_ROLE_TIME = 0,
  WATCHFACE_FONT_ROLE_DATE,
  WATCHFACE_FONT_ROLE_LOCATION,
  WATCHFACE_FONT_ROLE_TEXT,
  WATCHFACE_FONT_ROLE_COUNT
} WatchfaceFontRole;

typedef enum {
  WATCHFACE_COLOR_ROLE_PRIMARY_TEXT = 0,
  WATCHFACE_COLOR_ROLE_OUTOFRANGE_TEXT,
  WATCHFACE_COLOR_ROLE_DATE,
  WATCHFACE_COLOR_ROLE_TIME
} WatchfaceColorRole;

typedef struct {
  bool is_light_mode;
  GColor background;
  GColor primary_text;
  GColor outofrange_text;
  GColor date_text;
  GColor time_text;
} ColorPalette;

typedef struct {
  GFont chosen_fonts[WATCHFACE_FONT_ROLE_COUNT];
  uint32_t custom_font_resource_ids[WATCHFACE_FONT_ROLE_COUNT];
  GFont custom_fonts[WATCHFACE_FONT_ROLE_COUNT];
  uint8_t custom_fonts_loaded_count;
} FontBook;

bool is_theme_valid(const int theme);
bool is_theme_mixed(const int theme);