#include "climate.h"
#include "layout_blueprints.h"
#include "layout_style.h"
#include "watchface_layout.h"

// Stylist: Font lifecycle management

#define STYLIST_INVALID_FONT_RESOURCE_ID 0

static const uint32_t c_custom_fonts[WATCHFACE_FONT_ROLE_COUNT] = {
#ifdef PBL_PLATFORM_EMERY
    RESOURCE_ID_FONT_TIME_64,
    RESOURCE_ID_FONT_TEXT_18,
    RESOURCE_ID_FONT_TEXT_18,
    RESOURCE_ID_FONT_TEXT_18,
#elif PBL_PLATFORM_GABBRO
    RESOURCE_ID_FONT_TIME_72,
    RESOURCE_ID_FONT_TEXT_20,
    RESOURCE_ID_FONT_TEXT_20,
    RESOURCE_ID_FONT_TEXT_20,
#else
    RESOURCE_ID_FONT_TIME_44,
    RESOURCE_ID_FONT_TEXT_14,
    RESOURCE_ID_FONT_TEXT_14,
    RESOURCE_ID_FONT_TEXT_14,
#endif
};

static const char* c_system_fonts[WATCHFACE_FONT_ROLE_COUNT] = {
#ifdef PBL_PLATFORM_EMERY
    FONT_KEY_LECO_60_NUMBERS_AM_PM,
#elif PBL_PLATFORM_GABBRO
    FONT_KEY_LECO_60_BOLD_NUMBERS_AM_PM,
#else
    FONT_KEY_BITHAM_42_MEDIUM_NUMBERS,
#endif
    FULL_OR_COMPACT(FONT_KEY_GOTHIC_18_BOLD, FONT_KEY_GOTHIC_14_BOLD),
    FULL_OR_COMPACT(FONT_KEY_GOTHIC_18, FONT_KEY_GOTHIC_14),
    FULL_OR_COMPACT(FONT_KEY_GOTHIC_18, FONT_KEY_GOTHIC_14),
};

static const char* layout_system_font_for_role(
    WatchfaceFontRole role) {
  return (role < WATCHFACE_FONT_ROLE_COUNT) ? c_system_fonts[role]
                                            : c_system_fonts[WATCHFACE_FONT_ROLE_TEXT];
}

static uint32_t layout_custom_font_resource_id_for_role(
    WatchfaceFontRole role) {
  return (role < WATCHFACE_FONT_ROLE_COUNT) ? c_custom_fonts[role]
                                            : c_custom_fonts[WATCHFACE_FONT_ROLE_TEXT];
}

bool layout_watchface_initialize_fonts(
    FontBook* fontbook) {
  if (!fontbook) {
    return false;
  }

  for (WatchfaceFontRole i = 0; i < WATCHFACE_FONT_ROLE_COUNT; ++i) {
    // Start by selecting system fonts; custom fonts will replace these fonts
    fontbook->display_fonts[i] = fonts_get_system_font(layout_system_font_for_role(i));
    fontbook->custom_font_resource_ids[i] = layout_custom_font_resource_id_for_role(i);
  }

  return true;
}

bool layout_watchface_load_custom_fonts(
    FontBook* fontbook) {
  if (fontbook == NULL) {
    return false;
  }

  // We need to trim fontbook->custom_fonts at the end to prevent null-ptr dereference or
  // double-free in watchface_destroy(). unique_customs helps with that after system_fonts
  // and custom_fonts have been consolidated into one list
  GFont unique_customs[WATCHFACE_FONT_ROLE_COUNT] = {0};
  bool loaded_one_font = false;
  uint8_t custom_count = 0;
  for (WatchfaceFontRole role = 0; role < WATCHFACE_FONT_ROLE_COUNT; ++role) {
    // 1. Get the custom font resource-id
    const uint32_t c_resource = fontbook->custom_font_resource_ids[role];
    if (c_resource == STYLIST_INVALID_FONT_RESOURCE_ID) {
      continue;
    }

    // Find out if this font has been loaded in the past
    // If the font is on this list, it is already in unique_customs
    // GFont font = layout_find_loaded_custom_font(fontbook, role, c_resource);
    GFont found = NULL;
    uint8_t i = 0;
    // DO NOT CHANGE THIS DO..WHILE loop.
    // This helps you check the first entry in the custom_fonts row
    // Alternatively, increase the value of max by 1 before the for..loop
    do {
      // Find the font in the shared font array
      found = fontbook->deduped_custom_fonts[i];

      // c_font != NULL protects from NULL deref if custom-font for that id wasn't loaded.
      if ((NULL != found) && (fontbook->custom_font_resource_ids[i] == c_resource)) {
        break;
      }
      // The id didn't match, so reset `found`; if not, we have a returned font-id mismatch
      found = NULL;
      ++i;
    } while (i < role);

    // This font might already be assigned to another role. Nonetheless, add it to the fontbook.
    if (found != NULL) {
      fontbook->deduped_custom_fonts[role] = found;
      loaded_one_font = true;
      continue;
    }

    fontbook->deduped_custom_fonts[role] = fonts_load_custom_font(resource_get_handle(c_resource));
    if (NULL == fontbook->deduped_custom_fonts[role]) {
      APP_LOG(
          APP_LOG_LEVEL_WARNING,
          "Failed to load watchface custom font resource %u",
          c_resource);
    } else {
      // This is the first time this font was loaded. it should be added to
      // unique_customs so that it can be safely released during watchface_destroy
      unique_customs[custom_count++] = fontbook->deduped_custom_fonts[role];
      loaded_one_font = true;
    }
    // We continue as there are fallback system fonts that are always selected
  }

  if (loaded_one_font) {
    for (uint8_t i = 0; i < WATCHFACE_FONT_ROLE_COUNT; ++i) {
      if (fontbook->deduped_custom_fonts[i]) {
        fontbook->display_fonts[i] = fontbook->deduped_custom_fonts[i];
      }
    }
    // Now, we should zero out the deduped_custom_fonts
    memset(fontbook->deduped_custom_fonts, 0, sizeof(fontbook->deduped_custom_fonts));
    for (uint8_t i = 0; i < ARRAY_LENGTH(unique_customs); ++i) {
      if (unique_customs[i]) {
        fontbook->deduped_custom_fonts[i] = unique_customs[i];
      } else
        break;
    }
  }
  return loaded_one_font;
}

void layout_watchface_unload_custom_fonts(
    FontBook* fontbook) {
  if (!fontbook) {
    return;
  }

  // Unload all custom fonts in the input array
  GFont current = NULL;
  for (uint8_t i = 0; i < ARRAY_LENGTH(fontbook->deduped_custom_fonts); ++i) {
    current = fontbook->deduped_custom_fonts[i];
    if (current) {
      fonts_unload_custom_font(current);
      fontbook->deduped_custom_fonts[i] = NULL;
    } else
      break;
  }
}

// Stylist: Color Palettes
#ifdef PBL_COLOR
static const ColorPalette oxford_palette = {
    .is_light_mode = false,
    .background = GColorOxfordBlue,
    .time_text = GColorCeleste,
    .date_text = GColorCeleste,
    .primary_text = GColorCeleste,
    .outofrange_text = GColorLightGray,
};

static const ColorPalette celeste_palette = {
    .is_light_mode = true,
    .background = GColorCeleste,
    .time_text = GColorOxfordBlue,
    .date_text = GColorOxfordBlue,
    .primary_text = GColorOxfordBlue,
    .outofrange_text = GColorDarkGray,
};
#endif

static const ColorPalette w_on_b_palette = {
    .is_light_mode = false,
    .background = GColorBlack,
    .time_text = GColorWhite,
    .date_text = GColorWhite,
    .primary_text = GColorWhite,
    .outofrange_text = GColorLightGray,
};

static const ColorPalette b_on_w_palette = {
    .is_light_mode = true,
    .background = GColorWhite,
    .time_text = GColorBlack,
    .date_text = GColorBlack,
    .primary_text = GColorBlack,
    .outofrange_text = GColorLightGray,
};

// API Contract: If style is a valid value, the palette will always be non-NULL
// Invariant satisfied because the value assigned to palette is a pointer to
// static-constant structs with module-scope.
void layout_watchface_update_palette(
    WatchfaceSurfaceStyle* style,
    const SupportedTheme theme) {
  if (!style || !is_theme_valid(theme)) {
    return;
  }
  const ColorPalette* pal = NULL;
  switch (theme) {
    case THEME_B_ON_W:
      pal = &b_on_w_palette;
      break;
    case THEME_W_ON_B:
      pal = &w_on_b_palette;
      break;
#ifdef PBL_COLOR
    case THEME_CELESTE:
      pal = &celeste_palette;
      break;
    case THEME_OXFORD:
      pal = &oxford_palette;
      break;
#endif
    default:
      pal = &b_on_w_palette;
      break;
  }
  style->palette = pal;
}

inline bool is_theme_valid(
    const int theme) {
  switch (theme) {
    case THEME_B_ON_W:
    case THEME_W_ON_B:
    case THEME_MIXED_BW_WB:
      return true;
#ifdef PBL_COLOR
    case THEME_CELESTE:
    case THEME_OXFORD:
    case THEME_MIXED_BW_OX:
    case THEME_MIXED_CEL_WB:
    case THEME_MIXED_CEL_OX:
      return true;
#endif
    default:
      return false;
  }
}

inline bool is_theme_mixed(
    const int theme) {
  switch (theme) {
    case THEME_MIXED_BW_WB:
      return true;
#ifdef PBL_COLOR
    case THEME_MIXED_BW_OX:
    case THEME_MIXED_CEL_WB:
    case THEME_MIXED_CEL_OX:
      return true;
#endif
    default:
      return false;
  }
}

inline GColor watchface_color_for_role(
    const ColorPalette* palette,
    const WatchfaceColorRole role) {
  if (!palette) {
    return GColorWhite;
  }

  switch (role) {
    case WATCHFACE_COLOR_ROLE_PRIMARY_TEXT:
      return palette->primary_text;
    case WATCHFACE_COLOR_ROLE_OUTOFRANGE_TEXT:
      return palette->outofrange_text;
    case WATCHFACE_COLOR_ROLE_DATE:
      return palette->date_text;
    case WATCHFACE_COLOR_ROLE_TIME:
      return palette->time_text;
    default:
      return palette->primary_text;
  }
}
