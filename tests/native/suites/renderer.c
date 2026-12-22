#include "modules/substratum_renderer.h"
#include "test_runner.h"

// Exercise production text-layer creation and rollback alongside climate's own shims.
#define substratum_renderer_create_text_layers create_text_layers
#define substratum_renderer_create_icon_layer renderer_unused_create_icon_layer
#define substratum_renderer_update_text_layers renderer_unused_update_text_layers
#define substratum_renderer_mark_info_outofrange renderer_unused_mark_info_outofrange
#define substratum_renderer_color_for_role renderer_unused_color_for_role
#define substratum_renderer_draw_bitmap_in_rect renderer_unused_draw_bitmap_in_rect
#define layer_add_child renderer_layer_add_child
#define text_layer_destroy renderer_text_layer_destroy

TextLayer* text_layer_create(GRect frame);
void text_layer_destroy(TextLayer* layer);
void text_layer_set_background_color(
    TextLayer* layer,
    GColor color);
void text_layer_set_font(
    TextLayer* layer,
    GFont font);
void text_layer_set_text_alignment(
    TextLayer* layer,
    GTextAlignment alignment);
Layer* text_layer_get_layer(const TextLayer* layer);
void layer_add_child(
    Layer* parent,
    Layer* child);

// Declarations for renderer paths that this suite does not link or execute.
void text_layer_set_text_color(
    TextLayer* layer,
    GColor color);
void text_layer_set_text(
    TextLayer* layer,
    const char* text);
void graphics_draw_line(
    GContext* ctx,
    GPoint from,
    GPoint to);
void graphics_fill_circle(
    GContext* ctx,
    GPoint center,
    uint16_t radius);
void graphics_draw_circle(
    GContext* ctx,
    GPoint center,
    uint16_t radius);
void graphics_context_set_stroke_color(
    GContext* ctx,
    GColor color);
void graphics_context_set_stroke_width(
    GContext* ctx,
    uint8_t width);
void graphics_draw_bitmap_in_rect(
    GContext* ctx,
    const GBitmap* bitmap,
    GRect rect);
void gpath_draw_filled(
    GContext* ctx,
    GPath* path);
void gpath_draw_outline(
    GContext* ctx,
    GPath* path);
GColor gcolor_legible_over(GColor color);

#include "../../../src/modules/substratum_renderer.c"

struct Layer {
  Layer* parent;
};

struct TextLayer {
  GRect frame;
  Layer layer;
  GColor background;
  GFont font;
  GTextAlignment alignment;
  bool live;
};

static Layer root;
static char font;
static TextLayer allocations[2 * OVERLAPPING_TEXT_LAYER_COUNT];
static TextLayer sentinel;
static TextLayer* layers[OVERLAPPING_TEXT_LAYER_COUNT + 1];
static unsigned int attempts;
static unsigned int fail_on_attempt;
static unsigned int allocated;
static unsigned int attached;
static unsigned int destroyed;

// Width 21 gives the shifted layer exactly enough room.
static WatchfaceTextSubstratum text;

void test_renderer__initialize(
    void) {
  text = (WatchfaceTextSubstratum){
      .frame = GRect(11, 13, 21, 18),
      .context_width = 20,
      .alignment = GTextAlignmentRight,
  };
  memset(&root, 0, sizeof(root));
  memset(allocations, 0, sizeof(allocations));
  memset(layers, 0, sizeof(layers));
  sentinel = (TextLayer){.live = true};
  layers[OVERLAPPING_TEXT_LAYER_COUNT] = &sentinel;
  attempts = 0;
  fail_on_attempt = 0;
  allocated = 0;
  attached = 0;
  destroyed = 0;
}

TextLayer* text_layer_create(
    GRect frame) {
  if (++attempts == fail_on_attempt) return NULL;

  cl_assert(allocated < ARRAY_LENGTH(allocations));
  TextLayer* layer = &allocations[allocated++];
  *layer = (TextLayer){.frame = frame, .background = GColorBlack, .live = true};
  return layer;
}

void text_layer_destroy(
    TextLayer* layer) {
  cl_assert(layer != NULL);
  cl_assert(layer != &sentinel);
  cl_assert(layer->live);
  layer->layer.parent = NULL;
  layer->live = false;
  ++destroyed;
}

void text_layer_set_background_color(
    TextLayer* layer,
    GColor color) {
  cl_assert(layer->live);
  layer->background = color;
}

void text_layer_set_font(
    TextLayer* layer,
    GFont selected_font) {
  cl_assert(layer->live);
  layer->font = selected_font;
}

void text_layer_set_text_alignment(
    TextLayer* layer,
    GTextAlignment alignment) {
  cl_assert(layer->live);
  layer->alignment = alignment;
}

Layer* text_layer_get_layer(
    const TextLayer* layer) {
  cl_assert(layer->live);
  return (Layer*)&layer->layer;
}

void layer_add_child(
    Layer* parent,
    Layer* child) {
  cl_assert_equal_p(&root, parent);
  cl_assert_equal_p(NULL, child->parent);
  child->parent = parent;
  ++attached;
}

static void check_layer(
    const TextLayer* layer,
    unsigned int allocation,
    int16_t x) {
  cl_assert_equal_p(&allocations[allocation], layer);
  cl_assert(layer->live);
  cl_assert_equal_p(&root, layer->layer.parent);
  cl_assert_equal_i(x, layer->frame.origin.x);
  cl_assert_equal_i(13, layer->frame.origin.y);
  cl_assert_equal_i(20, layer->frame.size.w);
  cl_assert_equal_i(18, layer->frame.size.h);
  cl_assert_equal_i(GColorClear.argb, layer->background.argb);
  cl_assert_equal_p(&font, layer->font);
  cl_assert_equal_i(GTextAlignmentRight, layer->alignment);
}

static void check_cleanup(
    void) {
  cl_check(allocated == destroyed);
  cl_check(attached == 0);
  cl_check(layers[0] == NULL);
  cl_check(layers[1] == NULL);
  cl_check(layers[OVERLAPPING_TEXT_LAYER_COUNT] == &sentinel);
  for (unsigned int i = 0; i < allocated; ++i) {
    cl_check(!allocations[i].live);
    cl_check(allocations[i].layer.parent == NULL);
  }
}

void test_renderer__creates_one_layer(
    void) {
  text.frame.size.w = 20;
  layers[1] = &sentinel;
  bool success = create_text_layers(&root, &text, layers, 1, &font);

  cl_check(success);
  cl_check(destroyed == 0);
  cl_check(attempts == 1);
  cl_check(attached == 1);
  cl_check(layers[1] == &sentinel);
  check_layer(layers[0], 0, 11);
}

void test_renderer__creates_two_layers_at_width_boundary(
    void) {
  cl_assert(create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT, &font));

  cl_assert_equal_i(2, attempts);
  cl_assert_equal_i(2, attached);
  cl_assert_equal_i(0, destroyed);
  check_layer(layers[0], 0, 11);
  check_layer(layers[1], 1, 12);
  cl_assert_equal_p(&sentinel, layers[OVERLAPPING_TEXT_LAYER_COUNT]);
}

void test_renderer__rejects_invalid_arguments(
    void) {
  layers[0] = &sentinel;
  cl_check(!create_text_layers(NULL, &text, layers, 1, &font));
  cl_check(!create_text_layers(&root, NULL, layers, 1, &font));
  cl_check(!create_text_layers(&root, &text, NULL, 1, &font));
  cl_check(!create_text_layers(&root, &text, layers, 0, &font));
  cl_check(!create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT + 1, &font));
  cl_check(!create_text_layers(&root, &text, layers, UINT8_MAX, &font));
  cl_assert_equal_i(0, attempts);
  cl_assert_equal_i(0, attached);
  cl_assert_equal_i(0, destroyed);
  cl_assert_equal_p(&sentinel, layers[0]);
  cl_assert_equal_p(&sentinel, layers[OVERLAPPING_TEXT_LAYER_COUNT]);
}

void test_renderer__first_allocation_failure(
    void) {
  fail_on_attempt = 1;
  cl_assert(!create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT, &font));

  cl_assert_equal_i(1, attempts);
  check_cleanup();
}

void test_renderer__single_layer_failure_leaves_adjacent_slot_alone(
    void) {
  layers[1] = &sentinel;
  fail_on_attempt = 1;
  cl_assert(!create_text_layers(&root, &text, layers, 1, &font));

  cl_assert_equal_i(1, attempts);
  cl_assert_equal_i(0, attached);
  cl_assert_equal_i(0, destroyed);
  cl_assert_equal_p(NULL, layers[0]);
  cl_assert_equal_p(&sentinel, layers[1]);
}

void test_renderer__second_allocation_failure(
    void) {
  fail_on_attempt = 2;
  cl_assert(!create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT, &font));

  cl_assert_equal_i(2, attempts);
  cl_assert_equal_i(1, allocated);
  check_cleanup();
}

void test_renderer__first_layer_exceeds_frame(
    void) {
  text.frame.size.w = 19;
  cl_assert(!create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT, &font));

  check_cleanup();
}

void test_renderer__shifted_layer_exceeds_frame(
    void) {
  text.frame.size.w = 20;
  cl_assert(!create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT, &font));

  check_cleanup();
}

void test_renderer__failure_does_not_destroy_unvisited_slot(
    void) {
  // A preexisting pointer in an output slot is not owned by this create call.
  layers[1] = &sentinel;
  fail_on_attempt = 1;
  cl_assert(!create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT, &font));

  cl_assert_equal_i(0, destroyed);
  cl_assert(sentinel.live);
}

void test_renderer__retry_after_partial_failure(
    void) {
  fail_on_attempt = 2;
  cl_assert(!create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT, &font));
  check_cleanup();

  cl_assert(create_text_layers(&root, &text, layers, OVERLAPPING_TEXT_LAYER_COUNT, &font));
  cl_assert_equal_i(3, allocated);
  cl_assert_equal_i(1, destroyed);
  check_layer(layers[0], 1, 11);
  check_layer(layers[1], 2, 12);
}
