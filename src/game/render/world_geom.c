/* Modular unit render/world_geom: WorldGeom_LoadCollisionMesh. */

#include "game_api.h"
#include "render/models_and_anim.h"

void WorldGeom_LoadCollisionMesh(u16 * room_header) {
    RenderRomStageHeader *hdr = Render_U16PtrAsStageHdr(room_header);
    u32 stack_top = Memory_GetStackTop();
    RenderTexPaletteEntry *tex_slots = Render_PtrAsTexPalette(Render_AllocTaggedPtr((s32)hdr->tex_slot_count * 8, 0x18));
    u32 scratch_size = hdr->anim_frames_size;
    RenderTexMetaEntry *anim_slots = Render_PtrAsTexMeta(Render_AllocTaggedPtr((s32)hdr->anim_slot_count * 0xC, 0x19));
    u8 *scratch;
    u8 *anim_frames;
    u16 *tex_pixels;
    s32 decomp_size;
    u32 tex_bytes;
    u32 i;

    if (scratch_size < hdr->tex_pixels_size) {
        scratch_size = hdr->tex_pixels_size;
    }
    scratch = Render_PtrAsU8(Render_AllocTaggedPtr((s32)scratch_size, 0x2D));
    Dma_RomReadAligned((s32)(uintptr_t)(tex_slots), Render_GetEngineRomOffset(hdr->tex_slots.offset), hdr->tex_slot_count * 8U);
    Dma_RomReadAligned((s32)(uintptr_t)(anim_slots), Render_GetEngineRomOffset(hdr->anim_slots.offset), hdr->anim_slot_count * 0xCU);
    Dma_RomReadAligned((s32)(uintptr_t)(scratch), Render_GetEngineRomOffset(hdr->anim_frames_offset), hdr->anim_frames_size);

    decomp_size = Codec_GetEdDecompressedSize((s32)(uintptr_t)(scratch));
    if (decomp_size != 0) {
        anim_frames = Render_PtrAsU8(Render_AllocTaggedPtr(decomp_size, 0x1A));
        Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(anim_frames), (s32)(uintptr_t)(scratch));
    } else {
        anim_frames = Render_PtrAsU8(Render_AllocTaggedPtr((s32)hdr->anim_frames_size, 0x1A));
        memcpy(anim_frames, scratch, hdr->anim_frames_size);
    }

    Dma_RomReadAligned((s32)(uintptr_t)(scratch), Render_GetEngineRomOffset(hdr->tex_pixels_offset), hdr->tex_pixels_size);
    tex_bytes = (u32)Codec_GetEdDecompressedSize((s32)(uintptr_t)(scratch));
    if (tex_bytes != 0U) {
        tex_pixels = Render_PtrAsU16(Render_AllocTaggedPtr((s32)tex_bytes, 0x1B));
        Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(tex_pixels), (s32)(uintptr_t)(scratch));
    } else {
        tex_bytes = hdr->tex_pixels_size;
        tex_pixels = Render_PtrAsU16(Render_AllocTaggedPtr((s32)tex_bytes, 0x1B));
        memcpy(tex_pixels, scratch, hdr->tex_pixels_size);
    }

    if (gVideo_ApplyBrightnessGamma_Buffer[0] != 0) {
        u32 pixel_count = tex_bytes >> 1;
        for (i = 0; i < pixel_count; i++) {
            u16 px = tex_pixels[i];
            u32 r = (px >> 11) & 0x1FU;
            u32 g = (px >> 6) & 0x1FU;
            u32 b = (px >> 1) & 0x1FU;
            tex_pixels[i] = (u16)(Video_ApplyBrightnessGamma((s32)r, (s32)g, (s32)b) + (s32)(px & 1U));
        }
    }

    Memory_FreeTagged(scratch, 0x2D);
    hdr->tex_slots.ptr = tex_slots;
    hdr->anim_slots.ptr = anim_slots;

    for (i = 0; i < hdr->tex_slot_count; i++) {
        tex_slots[i].offset_or_ptr = (u32)(s32)(uintptr_t)(tex_pixels + tex_slots[i].offset_or_ptr);
    }
    for (i = 0; i < hdr->anim_slot_count; i++) {
        anim_slots[i].data_offset = (u32)(s32)(uintptr_t)(anim_frames + anim_slots[i].data_offset);
    }
    for (i = 0; i < hdr->anim_slot_count; i++) {
        u32 row_bytes = (u32)(anim_slots[i].height + 1U);
        u8 shift = anim_slots[i].shift_or_fmt;
        u8 *pixels = Render_PtrAsU8(Render_U32AsPtr(anim_slots[i].data_offset));
        u32 byte_count;
        if (shift >= 2U) {
            row_bytes *= shift;
        }
        byte_count = ((u32)(anim_slots[i].width + 1U) * row_bytes) >> 1;
        if (((anim_slots[i].flags & 1U) == 0U) && (byte_count != 0U)) {
            u32 b;
            for (b = 0; b < byte_count; b++) {
                u8 val = pixels[b];
                pixels[b] = (u8)((val >> 4) | ((val & 0xFU) << 4));
            }
        }
    }

    Memory_SetStackTop(stack_top);
}
