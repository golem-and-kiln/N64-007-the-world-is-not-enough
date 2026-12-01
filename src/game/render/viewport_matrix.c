/* Modular unit render/viewport_matrix: Viewport_EmitScissorRect. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Viewport_EmitScissorRect(s32 x, s32 y, s32 width, s32 height) {
    s32 clamped_x = x & 0xFFFF;
    s32 clamped_y = y & 0xFFFF;
    RenderGfxCmd *gfx = Render_NextDisplayListCmd();

    gfx->w0 = (u32)((((s32)((f32)clamped_x * 4.0f) & 0xFFF) << 12) |
                    ((s32)((f32)clamped_y * 4.0f) & 0xFFF) | 0xED000000U);
    gfx->w1 = (u32)((((s32)((f32)(clamped_x + (width & 0xFFFF)) * 4.0f) & 0xFFF) << 12) |
                    ((s32)((f32)(clamped_y + (height & 0xFFFF)) * 4.0f) & 0xFFF));
}
