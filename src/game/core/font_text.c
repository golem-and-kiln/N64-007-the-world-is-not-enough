/* Modular unit core/font_text: Font_ResolveIdFromFlags, Font_GetOverlayElementWrappedHeight, Font_MeasureWrappedTextHeight and helpers. */

#include "game_api.h"
#include "core/lists_and_pools.h"

s32 Font_ResolveIdFromFlags(u16 flags) {
    switch ((TwineFontFlagMask)(flags & (u16)TWINE_FONT_FLAG_MASK)) {
    case TWINE_FONT_FLAG_SMALL:
        return TWINE_FONT_SMALL;
    case TWINE_FONT_FLAG_LARGE:
        return TWINE_FONT_LARGE;
    case TWINE_FONT_FLAG_TITLE:
        return TWINE_FONT_TITLE;
    default:
        return TWINE_FONT_STANDARD;
    }
}

s32 Font_GetOverlayElementWrappedHeight(void *elem) {
    TwineOverlayNode *node = elem;

    if (node != NULL) {
        return Font_MeasureWrappedTextHeight(
            node->text_ptr,
            (u16)node->text_len,
            node->text_flags,
            Font_ResolveIdFromFlags(node->text_flags) & 0xFFFF,
            0);
    }
    return 0;
}

s32 Font_MeasureWrappedTextHeight(s32 text_ptr, u16 max_width, u16 flags, s32 font_id, s32 line_spacing) {
    TwineFontTable *table = Font_GetGlyphTable((u16)font_id);
    s8 *cursor = (OpaquePtr)(uintptr_t)(u32)(text_ptr);
    u32 wrap_limit = (u32)(line_spacing & 0xFFFF);
    u32 len_limit = (u32)max_width;
    s32 total_width = 0;
    s32 line_width = 0;
    u32 idx;

    (void)flags;
    if (table == NULL) {
        return 0;
    }

    for (idx = 0U; idx < len_limit; idx += 1U, cursor += 1) {
        u8 ch = (u8)(*cursor);

        switch ((TwineGlyphControlCode)ch) {
        case TWINE_GLYPH_CTRL_01:
        case TWINE_GLYPH_CTRL_02:
        case TWINE_GLYPH_CTRL_05:
        case TWINE_GLYPH_CTRL_06:
        case TWINE_GLYPH_CTRL_07:
            cursor += 1;
            idx += 1U;
            break;
        case TWINE_GLYPH_WRAP_WIDTH_3:
        case TWINE_GLYPH_WRAP_WIDTH_4:
            cursor += 1;
            idx += 1U;
            wrap_limit = (u32)((s32)(*cursor) << 1);
            break;
        case TWINE_GLYPH_TAB:
            total_width = ((total_width >> 5) + 1) << 5;
            break;
        case TWINE_GLYPH_NEWLINE:
            if (wrap_limit == 0U) {
                return total_width;
            }
            return line_width;
        case TWINE_GLYPH_SPACE:
            total_width += (s32)table->space_width;
            line_width += (s32)table->space_width;
            break;
        default:
        {
            s32 glyph_idx = (s32)ch - 0x21;
            s32 advance;

            if (wrap_limit != 0U) {
                u32 word_width = (u32)(Font_NextCodepoint(table, cursor) & 0xFFFF);

                if (((u32)line_width + word_width) >= wrap_limit) {
                    return line_width;
                }
            }

            if (table->kerning_table != NULL) {
                TwineFontKernEntry *kern_entry = &table->kerning_table[glyph_idx];
                u8 pair_idx;

                for (pair_idx = 0U; pair_idx < kern_entry->pair_count; pair_idx += 1U) {
                    if (kern_entry->pairs[pair_idx].match_char == ch) {
                        total_width -= (s32)kern_entry->pairs[pair_idx].kern_delta;
                        break;
                    }
                }
            }

            advance = (s32)table->glyphs[glyph_idx].advance + (s32)table->tracking;
            total_width += advance;
            line_width += advance;
            break;
        }
        }
    }

    if ((wrap_limit != 0U) && (wrap_limit < (u32)total_width)) {
        return (s32)wrap_limit;
    }
    return total_width;
}

s32 Font_GetOverlayElementCenteredOffset(void *elem) {
    TwineOverlayNode *node = elem;

    if (node != NULL) {
        return Font_GetCenteredTextOffset(
            node->text_ptr,
            (s32)(u16)node->text_len,
            (u16)(Font_ResolveIdFromFlags(node->text_flags) & 0xFFFF));
    }
    return 0;
}

s32 Font_GetOverlayElementTextWidth(void *elem) {
    TwineOverlayNode *node = elem;

    if (node != NULL) {
        return Font_MeasureTextWidth(
            node->text_ptr,
            (u16)node->text_len,
            Font_ResolveIdFromFlags(node->text_flags) & 0xFFFF);
    }
    return 0;
}

s32 Font_MeasureTextWidth(s32 text_ptr, u16 flags, s32 font_id) {
    TwineFontTable *table = Font_GetGlyphTable((u16)font_id);
    s8 *cursor = (OpaquePtr)(uintptr_t)(u32)(text_ptr);
    s8 *end_ptr;
    s32 cur_width = 0;
    s32 wrap_limit = 0;
    s32 line_count = 1;

    if (table == NULL) {
        return 0;
    }
    if (flags == 0U) {
        return line_count;
    }

    end_ptr = cursor + flags;
    while (cursor < end_ptr) {
        u8 ch = (u8)(*cursor);

        switch ((TwineGlyphControlCode)ch) {
        case TWINE_GLYPH_CTRL_01:
        case TWINE_GLYPH_CTRL_02:
            break;
        case TWINE_GLYPH_WRAP_WIDTH_3:
        case TWINE_GLYPH_WRAP_WIDTH_4:
            cursor += 1;
            wrap_limit = (s32)(*cursor) << 1;
            break;
        case TWINE_GLYPH_CTRL_06:
            cursor += 1;
            break;
        case TWINE_GLYPH_TAB:
        case TWINE_GLYPH_SPACE:
            cur_width += (s32)table->space_width;
            break;
        case TWINE_GLYPH_NEWLINE:
            line_count += 1;
            break;
        default:
        {
            s32 advance;

            if (wrap_limit != 0) {
                s32 word_width = Font_NextCodepoint(table, cursor) & 0xFFFF;

                if ((u32)(cur_width + word_width) >= (u32)wrap_limit) {
                    cur_width = 0;
                    line_count += 1;
                }
            }
            advance = (s32)table->glyphs[(s32)ch - 0x21].advance + (s32)table->tracking;
            cur_width += advance;
            break;
        }
        }
        cursor += 1;
    }
    return line_count;
}

s32 Font_GetCenteredTextOffset(s32 text_ptr, s32 font_id, u16 unused_flags) {
    s32 line_count = Font_MeasureTextWidth(text_ptr, (u16)(font_id & 0xFFFF), (s32)unused_flags);
    TwineFontTable *table = Font_GetGlyphTable(unused_flags);
    TwineFontMetricsBlob *metrics = (TwineFontMetricsBlob *)table->glyphs;
    u32 line_idx = (u32)(line_count - 1);
    u8 line_height;

    if (line_idx >= 0x7D01U) {
        line_idx = 0x7D00U;
    }
    line_height = metrics->line_height;
    return (s32)((line_idx * ((u32)line_height + 3U)) + (u32)line_height);
}

void *Font_GetGlyphTable(u16 font_id) {
    switch ((TwineFontId)font_id) {
    case TWINE_FONT_SMALL:
        return &gFont_GetGlyphTable_Block_1;
    case TWINE_FONT_STANDARD:
        return &gFont_GetGlyphTable_Block_2;
    case TWINE_FONT_LARGE:
        return &gFont_GetGlyphTable_Block_3;
    case TWINE_FONT_TITLE:
        return &gFont_GetGlyphTable_Block_4;
    case TWINE_FONT_MONO:
        return &gFont_GetGlyphTable_Block_5;
    default:
        return NULL;
    }
}

s32 Font_NextCodepoint(void *out_codepoint, s8 *text_ptr) {
    TwineFontTable *table = out_codepoint;
    s32 word_width = 0;
    s32 offset = 0;

    if ((table == NULL) || (text_ptr == NULL)) {
        return 0;
    }

    while (text_ptr[offset] != 0) {
        u8 ch = (u8)text_ptr[offset];

        if ((ch == '\t') || (ch == '\n') || (ch == ' ')) {
            break;
        }
        word_width += (s32)table->glyphs[(s32)ch - 0x21].advance + (s32)table->tracking;
        offset += 1;
    }
    return word_width & 0xFFFF;
}
