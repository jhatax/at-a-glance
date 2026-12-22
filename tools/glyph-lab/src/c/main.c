#include "glyph_lab_glyphs.h"
#include "modules/helper_computations.h"

#define GLYPH_COL_COUNT 2
#define GLYPH_ROW_COUNT 2
#define STATUS_HEIGHT 18
#define LABEL_HEIGHT 14
#define OUTER_PADDING_RECT 6
#define OUTER_PADDING_ROUND 12
#define CELL_PADDING 4

typedef struct {
  const char* label;
  int weather_code;
  bool is_day;
} ClimateCell;

typedef struct {
  const char* title;
  ClimateCell cells[GLYPH_COL_COUNT * GLYPH_ROW_COUNT];
} ClimatePageTemplate;

typedef struct {
  const char* title;
  int16_t icon_size;
} GlyphSizeMode;

typedef struct {
  Layer* icon_layer;
  GRect icon_area;
  GRect label_frame;
} GlyphTile;

static Window* s_window;
static Layer* s_canvas_layer;
static GlyphTile s_tiles[GLYPH_COL_COUNT * GLYPH_ROW_COUNT];
static GFont s_status_font;
static GFont s_label_font;
static uint8_t s_palette_index = 0;
static const char* const PALETTE_NAMES[] = {"DARK", "LIGHT", "DARK HC", "LIGHT HC"};
static int s_page_index = 0;

static const ClimatePageTemplate GLYPH_PAGE_TEMPLATES[] = {
    {
        .title = "CLEAR CLOUD",
        .cells =
            {
                {"CLEAR D", 0, true},
                {"CLEAR N", 0, false},
                {"PARTLY CLOUDY", 2, true},
                {"CLOUD", 3, false},
            },
    },
    {
        .title = "FOG DRIZZLE",
        .cells =
            {
                {"FOG", 45, false},
                {"DRIZZLE", 51, false},
                {"RAIN", 61, false},
                {"HEAVY", 65, false},
            },
    },
    {
        .title = "SLEET SNOW",
        .cells =
            {
                {"SLEET L", 56, false},
                {"SLEET H", 66, false},
                {"SNOW", 71, false},
                {"SNOW SH", 85, false},
            },
    },
    {
        .title = "SHOWERS ETC",
        .cells =
            {
                {"SHOWERS", 80, false},
                {"HEAVY SH", 82, false},
                {"STORM", 95, false},
                {"OUT OF RANGE", -1, false},
            },
    },
    {
        .title = "TROUBLE MAKERS",
        .cells =
            {
                {"PARTLY CLOUDY", 2, false},
                {"SLEET H", 66, false},
                {"SNOW", 71, false},
                {"SNOW SH", 85, false},
            },
    },
};

static const GlyphSizeMode GLYPH_SIZE_MODES[] = {
    {
        .title = "HAND 28",
        .icon_size = 28,
    },
    {
        .title = "HAND 18",
        .icon_size = 18,
    },
};

static const int GLYPH_PAGE_TEMPLATE_COUNT =
    sizeof(GLYPH_PAGE_TEMPLATES) / sizeof(GLYPH_PAGE_TEMPLATES[0]);

static const int GLYPH_PAGE_COUNT =
    (sizeof(GLYPH_PAGE_TEMPLATES) / sizeof(GLYPH_PAGE_TEMPLATES[0])) *
    (sizeof(GLYPH_SIZE_MODES) / sizeof(GLYPH_SIZE_MODES[0]));

static GRect content_bounds_for_layer(
    Layer* layer) {
  const int16_t padding = PBL_IF_ROUND_ELSE(OUTER_PADDING_ROUND, OUTER_PADDING_RECT);
  return grect_inset(layer_get_bounds(layer), GEdgeInsets(padding));
}

static void refresh_canvas() {
  if (!s_canvas_layer) {
    return;
  }

  const int size_index = s_page_index / GLYPH_PAGE_TEMPLATE_COUNT;
  const int16_t requested_size = GLYPH_SIZE_MODES[size_index].icon_size;
  for (uint8_t i = 0; i < ARRAY_LENGTH(s_tiles); ++i) {
    const GlyphTile* tile = &s_tiles[i];
    if (!tile->icon_layer) {
      continue;
    }

    const GRect* area = &tile->icon_area;
    const int16_t size = HELPER_MIN(requested_size, HELPER_MIN(area->size.w, area->size.h));
    layer_set_frame(
        tile->icon_layer,
        GRect(
            area->origin.x + (area->size.w - size) / 2,
            area->origin.y + (area->size.h - size) / 2,
            size,
            size));
    layer_set_bounds(tile->icon_layer, GRect(0, 0, size, size));
    layer_mark_dirty(tile->icon_layer);
  }
  layer_mark_dirty(s_canvas_layer);
}

static void draw_status(
    GContext* ctx,
    const GRect* bounds,
    const ColorPalette* palette) {
  char status[40];
  int size_index = s_page_index / GLYPH_PAGE_TEMPLATE_COUNT;
  int template_index = s_page_index % GLYPH_PAGE_TEMPLATE_COUNT;
  const GlyphSizeMode* size_mode = &GLYPH_SIZE_MODES[size_index];
  const ClimatePageTemplate* page_template = &GLYPH_PAGE_TEMPLATES[template_index];

  snprintf(
      status,
      sizeof(status),
      "%d/%d %s %s %s",
      s_page_index + 1,
      GLYPH_PAGE_COUNT,
      size_mode->title,
      page_template->title,
      PALETTE_NAMES[s_palette_index]);

  graphics_context_set_text_color(ctx, palette->primary_text);
  graphics_draw_text(
      ctx,
      status,
      s_status_font,
      GRect(bounds->origin.x, bounds->origin.y, bounds->size.w, STATUS_HEIGHT),
      GTextOverflowModeTrailingEllipsis,
      GTextAlignmentCenter,
      NULL);
}

static void draw_cell_label(
    GContext* ctx,
    const GRect* frame,
    const ColorPalette* palette,
    const char* label) {
  graphics_context_set_text_color(ctx, palette->outofrange_text);
  graphics_draw_text(
      ctx,
      label,
      s_label_font,
      *frame,
      GTextOverflowModeTrailingEllipsis,
      GTextAlignmentCenter,
      NULL);
}

static WatchfaceBolt s_bolt = {0};

static void icon_update_proc(
    Layer* layer,
    GContext* ctx) {
  const uint8_t index = *(const uint8_t*)layer_get_data(layer);
  const ClimateCell* cell =
      &GLYPH_PAGE_TEMPLATES[s_page_index % GLYPH_PAGE_TEMPLATE_COUNT].cells[index];
  const GRect bounds = layer_get_bounds(layer);
  ColorPalette palette;
  glyph_lab_select_palette(&palette, s_palette_index);

  // Match the watchface: the renderer draws in the icon layer's local coordinates.
  graphics_context_set_fill_color(ctx, palette.background);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  glyph_lab_draw_climate_icon(ctx, &bounds, &s_bolt, cell->weather_code, cell->is_day, &palette);
}

static void canvas_update_proc(
    Layer* layer,
    GContext* ctx) {
  GRect bounds = layer_get_bounds(layer);
  ColorPalette palette;
  const GRect content_bounds = content_bounds_for_layer(layer);
  const ClimateCell* cells = GLYPH_PAGE_TEMPLATES[s_page_index % GLYPH_PAGE_TEMPLATE_COUNT].cells;

  glyph_lab_select_palette(&palette, s_palette_index);
  graphics_context_set_fill_color(ctx, palette.background);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  draw_status(ctx, &content_bounds, &palette);

  for (uint8_t i = 0; i < ARRAY_LENGTH(s_tiles); ++i) {
    draw_cell_label(ctx, &s_tiles[i].label_frame, &palette, cells[i].label);
  }
}

static void select_click_handler(
    ClickRecognizerRef recognizer,
    void* ctx) {
  (void)recognizer;
  (void)ctx;

  s_palette_index = (s_palette_index + 1) % ARRAY_LENGTH(PALETTE_NAMES);
  refresh_canvas();
}

static void up_click_handler(
    ClickRecognizerRef recognizer,
    void* ctx) {
  (void)recognizer;
  (void)ctx;

  s_page_index = (s_page_index + GLYPH_PAGE_COUNT - 1) % GLYPH_PAGE_COUNT;
  s_bolt = (WatchfaceBolt){0};
  refresh_canvas();
}

static void down_click_handler(
    ClickRecognizerRef recognizer,
    void* ctx) {
  (void)recognizer;
  (void)ctx;

  s_page_index = (s_page_index + 1) % GLYPH_PAGE_COUNT;
  s_bolt = (WatchfaceBolt){0};
  refresh_canvas();
}

static void click_config_provider(
    void* ctx) {
  (void)ctx;

  window_single_click_subscribe(BUTTON_ID_UP, up_click_handler);
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click_handler);
  window_single_click_subscribe(BUTTON_ID_DOWN, down_click_handler);
}

static void main_window_load(
    Window* window) {
  Layer* root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  s_canvas_layer = layer_create(bounds);
  if (!s_canvas_layer) {
    return;
  }

  layer_set_update_proc(s_canvas_layer, canvas_update_proc);

  const GRect content = content_bounds_for_layer(s_canvas_layer);
  const int16_t cell_w = content.size.w / GLYPH_COL_COUNT;
  const int16_t cell_h = (content.size.h - STATUS_HEIGHT) / GLYPH_ROW_COUNT;
  for (uint8_t i = 0; i < ARRAY_LENGTH(s_tiles); ++i) {
    const int16_t x = content.origin.x + (i % GLYPH_COL_COUNT) * cell_w;
    const int16_t y = content.origin.y + STATUS_HEIGHT + (i / GLYPH_COL_COUNT) * cell_h;
    GlyphTile* tile = &s_tiles[i];
    tile->icon_area = GRect(
        x + CELL_PADDING,
        y + CELL_PADDING,
        cell_w - 2 * CELL_PADDING,
        cell_h - LABEL_HEIGHT - 2 * CELL_PADDING);
    tile->label_frame = GRect(x + 2, y + cell_h - LABEL_HEIGHT, cell_w - 4, LABEL_HEIGHT);

    tile->icon_layer = layer_create_with_data(tile->icon_area, sizeof(i));
    if (tile->icon_layer) {
      *(uint8_t*)layer_get_data(tile->icon_layer) = i;
      layer_set_update_proc(tile->icon_layer, icon_update_proc);
      layer_add_child(s_canvas_layer, tile->icon_layer);
    }
  }
  refresh_canvas();
  layer_add_child(root, s_canvas_layer);
}

static void main_window_unload(
    Window* window) {
  (void)window;

  for (uint8_t i = 0; i < ARRAY_LENGTH(s_tiles); ++i) {
    if (s_tiles[i].icon_layer) {
      layer_destroy(s_tiles[i].icon_layer);
      s_tiles[i].icon_layer = NULL;
    }
  }
  if (s_canvas_layer) {
    layer_destroy(s_canvas_layer);
    s_canvas_layer = NULL;
  }
}

static void init() {
  s_status_font = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
  s_label_font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
  glyph_lab_glyphs_init();
  s_window = window_create();
  if (!s_window) {
    return;
  }

  window_set_click_config_provider(s_window, click_config_provider);
  window_set_window_handlers(
      s_window,
      (WindowHandlers){
          .load = main_window_load,
          .unload = main_window_unload,
      });
  window_stack_push(s_window, true);
}

static void deinit() {
  glyph_lab_glyphs_deinit();
  if (s_window) {
    window_destroy(s_window);
    s_window = NULL;
  }
}

int main() {
  init();
  app_event_loop();
  deinit();
}
