#pragma once

#include <stddef.h>
#include <stdint.h>

#include "ui/aero_palette_kid.h"

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
} kid_dirty_rect_t;

typedef struct {
    kid_dirty_rect_t panel;
    kid_dirty_rect_t focus;
    kid_dirty_rect_t alert;
    kid_dirty_rect_t session;
} kid_ui_layout_t;

typedef struct {
    kid_ui_layout_t ltr;
    kid_ui_layout_t rtl;
} kid_ui_layout_pair_t;

/* Returns required invalidation count; writes at most rect_capacity rectangles. */
size_t kid_ui_render_delta(const aero_kid_ui_state_t *previous,
                           const aero_kid_ui_state_t *current,
                           const kid_ui_layout_pair_t *layout,
                           kid_dirty_rect_t *rects,
                           size_t rect_capacity);
