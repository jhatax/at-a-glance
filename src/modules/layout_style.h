#pragma once
#include <pebble.h>

// Define these types so that they are expressive where they are used.
typedef uint8_t SupportedTheme, WatchfaceFontRole, WatchfaceColorRole;

// Themes
static const SupportedTheme THEME_B_ON_W = 1 << 0;
static const SupportedTheme THEME_W_ON_B = 1 << 2;
static const SupportedTheme THEME_MIXED_BW_WB = THEME_B_ON_W | THEME_W_ON_B;
#ifdef PBL_COLOR
static const SupportedTheme THEME_CELESTE = 1 << 1;
static const SupportedTheme THEME_OXFORD = 1 << 3;
static const SupportedTheme THEME_MIXED_BW_OX = THEME_B_ON_W | THEME_OXFORD;
static const SupportedTheme THEME_MIXED_CEL_WB = THEME_CELESTE | THEME_W_ON_B;
static const SupportedTheme THEME_MIXED_CEL_OX = THEME_CELESTE | THEME_OXFORD;
#endif
static const SupportedTheme THEME_DEFAULT = THEME_B_ON_W;
static const SupportedTheme LIGHT_THEME_MASK = THEME_B_ON_W | PBL_IF_COLOR_ELSE(THEME_CELESTE, 0);
static const SupportedTheme DARK_THEME_MASK = THEME_W_ON_B | PBL_IF_COLOR_ELSE(THEME_OXFORD, 0);

// Font Roles
static const WatchfaceFontRole WATCHFACE_FONT_ROLE_TIME = 0;
static const WatchfaceFontRole WATCHFACE_FONT_ROLE_DATE = 1;
static const WatchfaceFontRole WATCHFACE_FONT_ROLE_LOCATION = 2;
static const WatchfaceFontRole WATCHFACE_FONT_ROLE_TEXT = 3;
#define WATCHFACE_FONT_ROLE_COUNT 4

// Color Roles
static const WatchfaceColorRole WATCHFACE_COLOR_ROLE_PRIMARY_TEXT = 0;
static const WatchfaceColorRole WATCHFACE_COLOR_ROLE_OUTOFRANGE_TEXT = 1;
static const WatchfaceColorRole WATCHFACE_COLOR_ROLE_DATE = 2;
static const WatchfaceColorRole WATCHFACE_COLOR_ROLE_TIME = 3;

typedef struct {
  bool is_light_mode;
  GColor background;
  GColor primary_text;
  GColor outofrange_text;
  GColor date_text;
  GColor time_text;
} ColorPalette;

typedef struct {
  // Starts out as ordered list of system fonts; each role's slot will be replaced
  // with loaded custom font if configured & available.
  GFont display_fonts[WATCHFACE_FONT_ROLE_COUNT];
  uint32_t custom_font_resource_ids[WATCHFACE_FONT_ROLE_COUNT];
  // Starts out as ordered list of loaded custom fonts (or NULL).
  // Flattened once display_fonts have been finalized as mix of system + custom fonts
  GFont deduped_custom_fonts[WATCHFACE_FONT_ROLE_COUNT];
} FontBook;

bool is_theme_valid(const int theme);
bool is_theme_mixed(const int theme);

GColor watchface_color_for_role(
    const ColorPalette* palette,
    const WatchfaceColorRole role);
