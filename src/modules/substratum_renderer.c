#include "substratum_renderer.h"

#include "layout_blueprints.h"
#include "substratum_computations.h"
#include "watchface_debug.h"

inline void substratum_renderer_draw_scaled_line_in_frame(
    GContext* ctx,
    const GRect* frame,
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1) {
  if (!ctx || !frame) {
    return;
  }

  graphics_draw_line(
      ctx,
      substratum_renderer_scale_icon_x_y_in_frame(frame, x0, y0),
      substratum_renderer_scale_icon_x_y_in_frame(frame, x1, y1));
}

inline void substratum_renderer_fill_scaled_rect_from_corners_in_frame(
    GContext* ctx,
    const GRect* frame,
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1) {
  if (!ctx || !frame) {
    return;
  }

  int16_t scaled_w = substratum_renderer_scale_icon_x(&frame->size, (x1 - x0));
  int16_t scaled_h = substratum_renderer_scale_icon_y(&frame->size, (y1 - y0));
  GRect rect = GRect(
      substratum_renderer_scale_icon_x_in_frame(frame, x0),
      substratum_renderer_scale_icon_y_in_frame(frame, y0),
      scaled_w,
      scaled_h);

  graphics_fill_rect(ctx, rect, 0, GCornerNone);
}

inline void substratum_renderer_fill_scaled_circle_in_frame(
    GContext* ctx,
    const GRect* frame,
    int16_t x,
    int16_t y,
    int16_t r) {
  if (!ctx || !frame) {
    return;
  }

  GPoint center = substratum_renderer_scale_icon_x_y_in_frame(frame, x, y);
  int16_t s_r = substratum_renderer_scale_icon_coord(&frame->size, r);
  graphics_fill_circle(ctx, center, s_r);
}

inline void substratum_renderer_draw_scaled_circle_in_frame(
    GContext* ctx,
    const GRect* frame,
    int16_t x,
    int16_t y,
    int16_t r) {
  if (!ctx || !frame) {
    return;
  }
  GPoint center = substratum_renderer_scale_icon_x_y_in_frame(frame, x, y);
  int16_t s_r = substratum_renderer_scale_icon_coord(&frame->size, r);
  graphics_draw_circle(ctx, center, s_r);
}

inline void substratum_renderer_draw_filled_bolt(
    GContext* ctx,
    const GRect* frame,
    WatchfaceBolt* bolt,
    const GColor background,
    const GColor fill_color) {
  if (!ctx || !frame || !bolt) {
    return;
  }

  // Remove any previous artifacts in the frame
  graphics_context_set_fill_color(ctx, background);
  graphics_fill_rect(ctx, *frame, 0, GCornerNone);

  const int8_t spine = 1;
  const int8_t shift = FULL_OR_COMPACT(2, 1);
  const int8_t center = (int8_t)(frame->size.w >> 1);
  const int8_t quarter = HELPER_ROUND_UP(center, 2);
  const int8_t dim = frame->size.w;

  if (!bolt->initialized) {
    GPoint* points = bolt->bolt_points;
    points[0] = GPoint(center + shift, shift);
    points[1] = GPoint(quarter, center);
    points[2] = GPoint(center + shift, center);
    points[3] = GPoint(center - shift, dim - shift);
    points[4] = GPoint(dim - quarter, center - spine);
    points[5] = GPoint(center - shift, center - spine);
    points[6] = points[0];

    bolt->initialized = true;
    bolt->path.points = bolt->bolt_points;
    bolt->path.num_points = ARRAY_LENGTH(bolt->bolt_points);
  };

  if (bolt->initialized) {
#if ATAGLANCE_DEBUG
    // draw a bounding box
    graphics_context_set_stroke_color(ctx, gcolor_legible_over(background));
    graphics_draw_rect(ctx, *frame);
#endif
    // fill the bolt
    graphics_context_set_fill_color(ctx, fill_color);
    gpath_draw_filled(ctx, &(bolt->path));

    // feather the bolt outline
    graphics_context_set_stroke_color(ctx, fill_color);
    graphics_context_set_stroke_width(ctx, spine);
    gpath_draw_outline(ctx, &(bolt->path));

    // offset the bolt by the spine
    bolt->path.offset = GPoint(0, -spine);
    // feather the offset bolt's outline
    gpath_draw_outline(ctx, &(bolt->path));
    bolt->path.offset = (GPoint){0};

    // feather the offset bolt's outline
    graphics_context_set_stroke_color(ctx, fill_color);
    graphics_context_set_stroke_width(ctx, spine);

    // Reset the offset to 0
    gpath_draw_outline(ctx, &(bolt->path));
  }
}

inline void substratum_renderer_draw_bitmap_in_rect(
    GContext* ctx,
    const GBitmap* bmp,
    const GRect* frame,
    GColor foreground) {
  if (!ctx || !bmp || !frame) {
    return;
  }

#if ATAGLANCE_DEBUG
  // Draw a bounding box
  graphics_context_set_stroke_color(ctx, foreground);
  graphics_draw_rect(ctx, *frame);
#endif
  graphics_draw_bitmap_in_rect(ctx, bmp, *frame);
}

void substratum_renderer_mark_info_outofrange(
    GContext* ctx,
    const GRect* frame,
    const GColor background) {
  if (!ctx || !frame) {
    return;
  }

  // Unavailable slash contract: keep the 28x28 design-space diagonal
  // shared across metric and weather glyphs so missing-data affordance
  // does not drift between modules. Stroke-width set to 2.
  graphics_context_set_stroke_color(ctx, background);
  graphics_context_set_stroke_width(ctx, 2);
  substratum_renderer_draw_scaled_line_in_frame(ctx, frame, 2, 2, 25, 25);
  graphics_context_set_stroke_color(ctx, gcolor_legible_over(background));
  substratum_renderer_draw_scaled_line_in_frame(ctx, frame, 2, 2, 6, 6);
  substratum_renderer_draw_scaled_line_in_frame(ctx, frame, 11, 11, 16, 16);
  substratum_renderer_draw_scaled_line_in_frame(ctx, frame, 21, 21, 25, 25);
}

// Module creation and lookup-helpers
bool substratum_renderer_create_text_layers(
    Layer* parent,
    const WatchfaceTextSubstratum* text,
    TextLayer** layers,
    const uint8_t count,
    GFont font) {
  if (!parent || !text || !layers ||
      !HELPER_VALUE_IN_RANGE(count, 1, OVERLAPPING_TEXT_LAYER_COUNT)) {
    return false;
  }

  GRect frame = text->frame;
  const int16_t text_w = text->context_width;
  const int16_t frame_w = text->frame.size.w;
  const int16_t h = frame.size.h;
  const int16_t y = frame.origin.y;
  int16_t x = frame.origin.x;
  uint8_t created = 0;
  // Initialize array with NULL TextLayer*
  memset(layers, 0, sizeof(TextLayer*) * count);
  for (uint8_t i = 0; i < count; ++i) {
    if ((text_w + i) <= frame_w) {
      TextLayer* layer = text_layer_create(GRect(x + i, y, text_w, h));
      if (!layer) {
        // All layers must be created else this is incomplete
        break;
      }
      layers[i] = layer;
      ++created;
    } else {
      break;
    }
  }
  if (count != created) {
    for (uint8_t i = 0; i < count; ++i) {
      TextLayer* curr = layers[i];
      if (curr) {
        text_layer_destroy(layers[i]);
        layers[i] = NULL;
      }
    }
    return false;
  } else {
    for (uint8_t i = 0; i < count; ++i) {
      TextLayer* layer = layers[i];
      text_layer_set_background_color(layer, GColorClear);
      text_layer_set_font(layer, font);
      text_layer_set_text_alignment(layer, text->alignment);
      layer_add_child(parent, text_layer_get_layer(layer));
    }
    return true;
  }
}

Layer* substratum_renderer_create_icon_layer(
    Layer* parent,
    const WatchfaceFrame* icon,
    LayerUpdateProc update_proc) {
  if (!parent || !icon) {
    return NULL;
  }

  Layer* layer = layer_create(*icon);
  if (!layer) {
    return NULL;
  }

  if (update_proc) {
    layer_set_update_proc(layer, update_proc);
  }
  layer_add_child(parent, layer);
  return layer;
}

void substratum_renderer_update_text_layers(
    TextLayer** layers,
    const uint8_t count,
    const char* text,
    GColor text_color) {
  if (!layers || !HELPER_VALUE_IN_RANGE(count, 1, OVERLAPPING_TEXT_LAYER_COUNT) || !text) {
    return;
  }

  TextLayer* current = NULL;
  for (uint8_t i = 0; i < count; ++i) {
    current = layers[i];
    if (!current) continue;
#if ATAGLANCE_DEBUG
    // Visual indicator of text layer size and text rendering
    GColor switched = gcolor_legible_over(text_color);
    text_layer_set_background_color(current, text_color);
    text_layer_set_text_color(current, switched);
#else
    text_layer_set_background_color(current, GColorClear);
    text_layer_set_text_color(current, text_color);
#endif
    text_layer_set_text(current, text);
  }
}

inline GColor substratum_renderer_color_for_role(
    const ColorPalette* palette,
    WatchfaceColorRole role) {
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
