/* Modular unit render/twine_anim_object: TwineAnimObject_ApplyBankEntry. */

#include "game_api.h"
#include "render/models_and_anim.h"

void TwineAnimObject_ApplyBankEntry(void * target, s32 entry_index, s32 bank_index) {
    RenderAnimQuadTarget *quad = Render_PtrAsAnimQuadTarget(target);
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();

    if (bank_index >= 0) {
        RenderRomStageHeader *bank_meta = registry[bank_index].bank_meta;
        if (bank_meta != NULL) {
            RenderTexMetaEntry *tex_meta = &bank_meta->anim_slots.ptr[entry_index];
            RenderTexPaletteEntry *pal_entry = &bank_meta->tex_slots.ptr[entry_index];
            u16 w = (u16)(tex_meta->width + 1U);
            u8 h = (u8)((tex_meta->height & 0xFFU) + 1U);

            quad->tex_data_offset = tex_meta->data_offset;
            quad->width = w;
            quad->draw_width = w;
            quad->flags_28.bytes.val_28 = h;
            quad->flags_28.bytes.val_29 = h;
            quad->flags_28.word_28 = (quad->flags_28.word_28 & ~3U) | (u32)(tex_meta->flags & 3U);
            quad->palette_offset = pal_entry->offset_or_ptr;
        }
    }
}
