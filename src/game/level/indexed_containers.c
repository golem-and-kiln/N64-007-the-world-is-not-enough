/* Modular unit level/indexed_containers: IndexedContainer_LayoutVisibleRows, IndexedContainer_Init, IndexedContainer_Destroy and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

void IndexedContainer_LayoutVisibleRows(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;
    s32 i;
    s32 selected_rows = 0;
    s32 total_rows = 0;
    s32 vis_rows;
    s32 old_scroll_row;
    s32 clamped_scroll;
    s32 row_accum;
    s32 next_sel;
    s32 y_accum;
    s32 scroll_px;
    s32 pos_y_base;
    s32 row_h;
    s32 span_h;
    s32 elem_y;
    s32 is_visible;
    s32 step;
    s32 neg_step;

    if ((container == NULL) || (container->on_draw == NULL)) {
        return;
    }
    for (i = 0; i < (s32)container->selected_idx; i++) {
        selected_rows += (s32)container->elements[i].row_span;
    }
    for (i = 0; i < (s32)container->element_count; i++) {
        total_rows += (s32)container->elements[i].row_span;
    }
    old_scroll_row = (s32)container->scroll_row;
    if (container->wrap_or_mode == 0U) {
        container->scroll_row = (u8)selected_rows;
    }
    if (selected_rows < (s32)container->scroll_row) {
        container->scroll_row = (u8)selected_rows;
    }
    if ((selected_rows - (s32)container->scroll_row) >= (s32)container->visible_rows) {
        container->scroll_row = (u8)selected_rows;
    }
    vis_rows = (s32)container->visible_rows;
    if ((total_rows - (s32)container->scroll_row) < vis_rows) {
        clamped_scroll = total_rows - vis_rows;
        if (clamped_scroll < 0) {
            clamped_scroll = 0;
        } else if (clamped_scroll >= 0x100) {
            clamped_scroll = 0xFF;
        }
        container->scroll_row = (u8)clamped_scroll;
        if (container->wrap_or_mode == 0U) {
            row_accum = 0;
            next_sel = 0;
            while (next_sel <= (s32)container->selected_idx) {
                row_accum += (s32)container->elements[next_sel].row_span;
                if (row_accum <= clamped_scroll) {
                    next_sel++;
                } else {
                    break;
                }
            }
            if (next_sel <= (s32)container->selected_idx) {
                container->selected_idx = (u8)next_sel;
            }
            row_accum = 0;
            for (i = (s32)container->selected_idx; i < (s32)container->element_count; i++) {
                row_accum += (s32)container->elements[i].row_span;
            }
            if (vis_rows < row_accum) {
                s32 cand = (s32)container->selected_idx + 1;
                if (cand < 0) {
                    cand = 0;
                } else if (cand > ((s32)container->element_count - 1)) {
                    cand = (s32)container->element_count - 1;
                }
                container->selected_idx = (u8)cand;
            }
        }
    }

    row_h = (s32)container->row_height;
    scroll_px = (s32)container->scroll_row * row_h;
    container->scroll_anim_y += (s16)(((s32)container->scroll_row - old_scroll_row) * row_h);
    y_accum = 0;
    pos_y_base = (s32)container->pos_y;
    for (i = 0; i < (s32)container->element_count; i++) {
        IndexedContainerElement *elem = &container->elements[i];
        elem_y = ((s32)container->scroll_anim_y + y_accum + pos_y_base) - scroll_px;
        elem->pos_y = (s16)elem_y;
        span_h = row_h * (s32)elem->row_span;
        y_accum += span_h;
        is_visible = ((elem_y + span_h) >= (pos_y_base - row_h)) &&
                     (elem_y < (pos_y_base + (row_h * vis_rows)));
        container->on_draw(elem, is_visible ? 1 : 0, (i == (s32)container->selected_idx) ? 1 : 0, elem_y);
    }

    if (Math_Fabsf((f32)container->scroll_anim_y) <= 2.0f) {
        container->scroll_anim_y = 0;
        return;
    }
    step = (s32)container->scroll_anim_y >> 2;
    neg_step = -step;
    if (neg_step < -8) {
        container->scroll_anim_y -= 8;
    } else if (neg_step >= 9) {
        container->scroll_anim_y += 8;
    } else {
        container->scroll_anim_y -= (s16)step;
    }
}

s32 IndexedContainer_Init(void *container_ptr, void *entries, u16 total_bytes, s8 initial_flag,
    u16 pos_x, u8 pos_y, u8 row_height, u8 max_rows, u8 visible_rows, void *on_draw, void *on_free) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;

    (void)initial_flag;
    if ((container == NULL) || (entries == NULL) || (total_bytes == 0U)) {
        return 0;
    }
    container->elements = (IndexedContainerElement *)entries;
    container->on_draw = (IndexedContainerDrawFn)on_draw;
    container->on_free = (IndexedContainerFreeFn)on_free;
    container->default_pos_x = pos_x;
    container->pos_y = pos_y;
    container->row_height = row_height;
    container->max_elements = max_rows;
    container->visible_rows = visible_rows;
    container->element_count = 0U;
    container->selected_idx = 0U;
    container->scroll_row = 0U;
    container->wrap_or_mode = 0U;
    container->scroll_enabled = 1U;
    container->scroll_scale = 1.0f;
    container->scroll_pos = 0.0f;
    container->scroll_anim_y = (s16)pos_y;
    return 1;
}

void IndexedContainer_Destroy(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;
    s32 i;

    if (container == NULL) {
        return;
    }
    if ((container->on_free != NULL) && (container->elements != NULL)) {
        for (i = 0; i < (s32)container->element_count; i++) {
            container->on_free(&container->elements[i]);
        }
    }
    container->element_count = 0U;
    container->selected_idx = 0U;
    container->scroll_row = 0U;
    container->elements = NULL;
}

void *IndexedContainer_AddEntry(void *container_ptr, void *item_ptr, s8 item_type, s8 enabled_flag) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;
    IndexedContainerElement *elem;
    s32 y_pos;

    (void)enabled_flag;
    if ((container == NULL) || (container->elements == NULL)) {
        return NULL;
    }
    if (container->element_count >= container->max_elements) {
        return NULL;
    }
    elem = &container->elements[container->element_count];
    elem->item_ptr = item_ptr;
    elem->pos_x = container->default_pos_x;
    y_pos = (s32)container->pos_y + ((s32)container->element_count * (s32)container->row_height);
    elem->pos_y = (s16)y_pos;
    elem->item_type = item_type;
    elem->row_span = 1U;
    container->element_count++;
    IndexedContainer_LayoutVisibleRows(container);
    return elem;
}

s32 IndexedContainer_GetEntry(void *container_ptr, s8 index) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;
    s32 idx = (s32)(u8)index;

    if ((container == NULL) || (container->elements == NULL)) {
        return 0;
    }
    if (idx >= (s32)container->element_count) {
        return 0;
    }
    return (s32)(uintptr_t)(&container->elements[idx]);
}

void *TwineIndexedContainer_GetSelectedElement(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;

    if (container == NULL) {
        return NULL;
    }
    return &container->elements[container->selected_idx];
}

s32 IndexedContainer_SetSelectedIndex(void *container_ptr, s16 target_index) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;
    s32 idx = (s32)target_index;

    if ((container == NULL) || (container->element_count == 0U)) {
        return 0;
    }
    if (idx < 0) {
        idx = (container->wrap_or_mode != 0U) ? ((s32)container->element_count - 1) : 0;
    } else if (idx >= (s32)container->element_count) {
        idx = (container->wrap_or_mode != 0U) ? 0 : ((s32)container->element_count - 1);
    }
    container->selected_idx = (u8)idx;
    if (idx < (s32)container->scroll_row) {
        container->scroll_row = (u8)idx;
    } else if (idx >= ((s32)container->scroll_row + (s32)container->visible_rows)) {
        container->scroll_row = (u8)((idx - (s32)container->visible_rows) + 1);
    }
    IndexedContainer_LayoutVisibleRows(container);
    return 1;
}

void IndexedContainer_StepNextTwo(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;

    if (container != NULL) {
        IndexedContainer_SetSelectedIndex(container, (s16)((s32)container->selected_idx + 2));
    }
}

void IndexedContainer_StepPrevTwo(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;

    if (container != NULL) {
        IndexedContainer_SetSelectedIndex(container, (s16)((s32)container->selected_idx - 2));
    }
}

void IndexedContainer_StepNext(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;

    if (container != NULL) {
        IndexedContainer_SetSelectedIndex(container, (s16)((s32)container->selected_idx + 1));
    }
}

void IndexedContainer_StepPrev(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;

    if (container != NULL) {
        IndexedContainer_SetSelectedIndex(container, (s16)((s32)container->selected_idx - 1));
    }
}

s32 IndexedContainer_IsAtStart(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;

    return (container->selected_idx == 0U) ? 1 : 0;
}

s32 IndexedContainer_IsAtEnd(void *container_ptr) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;

    return ((s32)container->selected_idx >= ((s32)container->element_count - 1)) ? 1 : 0;
}

void IndexedContainer_SetScrollOffset(void *container_ptr, s8 scroll_offset) {
    IndexedContainer *container = (IndexedContainer *)container_ptr;
    s32 max_scroll;
    s32 clamped = (s32)scroll_offset;

    if (container == NULL) {
        return;
    }
    max_scroll = (s32)container->element_count - (s32)container->visible_rows;
    if (max_scroll < 0) {
        max_scroll = 0;
    }
    if (clamped < 0) {
        clamped = 0;
    } else if (clamped > max_scroll) {
        clamped = max_scroll;
    }
    container->scroll_row = (u8)clamped;
    IndexedContainer_LayoutVisibleRows(container);
}

void IndexedContainer_RefreshScroll(void *container_ptr) {
    IndexedContainer_LayoutVisibleRows(container_ptr);
}
