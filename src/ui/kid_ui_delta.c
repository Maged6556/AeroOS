#include "ui/kid_ui_delta.h"

static int rect_equal(const kid_dirty_rect_t *a, const kid_dirty_rect_t *b)
{
    return a->x == b->x && a->y == b->y &&
           a->width == b->width && a->height == b->height;
}

static void append_rect(kid_dirty_rect_t *out,
                        size_t *count, const kid_dirty_rect_t *rect)
{
    size_t i;
    for (i = 0; i < *count; ++i) {
        if (rect_equal(&out[i], rect))
            return;
    }
    out[*count] = *rect;
    ++*count;
}

size_t kid_ui_render_delta(const aero_kid_ui_state_t *previous,
                           const aero_kid_ui_state_t *current,
                           const kid_ui_layout_pair_t *layout,
                           kid_dirty_rect_t *rects,
                           size_t rect_capacity)
{
    const kid_ui_layout_t *active;
    kid_dirty_rect_t generated[4];
    size_t count = 0;
    size_t i, write_count;

    if (previous == 0 || current == 0 || layout == 0 ||
        (rects == 0 && rect_capacity != 0))
        return 0;

    active = current->rtl != 0 ? &layout->rtl : &layout->ltr;

    if (previous->enabled != current->enabled ||
        previous->rtl != current->rtl ||
        previous->scale_x2 != current->scale_x2 ||
        previous->calm_palette != current->calm_palette) {
        append_rect(generated, &count, &active->panel);
        goto copy_out;
    }

    if (current->enabled == 0)
        return 0;
    if (previous->focused_btn != current->focused_btn)
        append_rect(generated, &count, &active->focus);
    if (previous->alert_kind != current->alert_kind ||
        previous->alert_frames_rem != current->alert_frames_rem)
        append_rect(generated, &count, &active->alert);
    if (previous->session_rem_sec != current->session_rem_sec)
        append_rect(generated, &count, &active->session);

copy_out:
    write_count = count < rect_capacity ? count : rect_capacity;
    for (i = 0; i < write_count; ++i)
        rects[i] = generated[i];
    return count;
}
