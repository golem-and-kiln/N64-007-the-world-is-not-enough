/* Modular unit render/world_render: Render_DrawViewportFrame, Render_AllocScratchRoot and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"


void *Render_AllocScratchRootPtr(void) {
    RenderVisualComponent **root = Render_PtrAsVisualPtr(Render_AllocTaggedPtr(8, 0xF));
    *root = NULL;
    return root;
}

void Render_DrawViewportFrame(void * camera, s32 unused_arg, s32 pass_flags) {
    RenderCameraState *cam = Render_PtrAsCamera(camera);
    RenderHudDrawCmd *cmd = cam->hud_cmd_head;
    f32 pos_x_f = cam->hud_offset_x + cam->hud_scroll_x;
    f32 pos_y_f = cam->hud_offset_y + cam->hud_scroll_y;
    u8 needs_init = TRUE;

    (void)unused_arg;

    if (cmd != NULL) {
        s32 pos_x = (s32)pos_x_f;
        s32 pos_y = (s32)pos_y_f;
        do {
            if ((s32)((cmd->pass_bits >> 2) & 0x3FU) == pass_flags) {
                u32 cmd_word = cmd->cmd_word;
                u16 flags = cmd->sub_flags;
                u32 env_word = cmd->env_word;
                if ((flags & 0x1000U) != 0U) {
                    u16 scissor_y = cmd->scissor_y;
                    u8 scissor_h = cmd->scissor_h;
                    u32 h_scaled = scissor_h;
                    if (gHud_DrawSplitscreenBorders_Flag != 0) {
                        h_scaled *= 2U;
                        scissor_y = (u16)(scissor_y * 2U);
                    }
                    Viewport_EmitScissorRect(cmd->scissor_x, (s32)(scissor_y & 0xFFFFU), cmd->scissor_w, (s32)h_scaled);
                } else if ((flags & 0x2000U) != 0U) {
                    Viewport_EmitCameraScissor(camera);
                } else if ((cmd_word & 0xFFU) >= 5U) {
                    u32 alpha = cmd_word & 0xFFU;
                    if (needs_init == TRUE) {
                        Render_ResetHudSpriteState();
                        needs_init = FALSE;
                        Render_SetCycleType(camera, gCamera_UpdateScreenFlash_State);
                        alpha = cmd_word & 0xFFU;
                    }
                    if (alpha != 0U) {
                        RenderGfxCmd *gfx;
                        if ((cmd->sub_flags & 0x400U) != 0U) {
                            if (gRender_DrawViewportFrame_Buffer[0] == 0) {
                                gfx = Render_NextDisplayListCmd();
                                gRender_DrawViewportFrame_Buffer[0] = 1;
                                gfx->w0 = 0xE3001201U;
                                gfx->w1 = 0x2000U;
                            }
                        } else if (gRender_DrawViewportFrame_Buffer[0] != 0) {
                            gfx = Render_NextDisplayListCmd();
                            gRender_DrawViewportFrame_Buffer[0] = 0;
                            gfx->w0 = 0xE3001201U;
                            gfx->w1 = 0U;
                        }
                        if (cmd->text_or_ptr != 0U) {
                            if ((cmd->sub_flags & 0x20U) != 0U) {
                                gfx = Render_NextDisplayListCmd();
                                gRender_DrawHudTextOrBar_Flag_1 = 1;
                                gfx->w0 = 0xFA000000U;
                                gfx->w1 = cmd_word & 0xFFU;
                                gfx = Render_NextDisplayListCmd();
                                gfx->w0 = 0xFB000000U;
                                gfx->w1 = 0U;
                                Render_DrawHudTextOrBar((s32)(pos_x_f + 1.0f), (s32)(pos_y_f + 1.0f), cmd, Render_PtrAsS32(gfx));
                            }
                            gfx = Render_NextDisplayListCmd();
                            gRender_DrawHudTextOrBar_Flag_1 = 0;
                            gfx->w0 = 0xFA000000U;
                            gfx->w1 = cmd_word;
                            gfx = Render_NextDisplayListCmd();
                            gfx->w0 = 0xFB000000U;
                            gfx->w1 = env_word & 0xFFFFFF00U;
                            Render_DrawHudTextOrBar(pos_x, pos_y, cmd, Render_PtrAsS32(gfx));
                        } else {
                            if ((cmd->sub_flags & 0x20U) != 0U) {
                                RenderGfxCmd *shadow_gfx = Render_NextDisplayListCmd();
                                shadow_gfx->w0 = 0xFA000000U;
                                shadow_gfx->w1 = cmd_word & 0xFFU;
                                gfx = Render_NextDisplayListCmd();
                                gfx->w0 = 0xFB000000U;
                                gfx->w1 = 0U;
                                if ((cmd->pass_bits & 3U) != 1U) {
                                    Render_DrawHudSprite((s32)(pos_x_f + 1.0f), (s32)(pos_y_f + 1.0f), cmd);
                                } else {
                                    gfx = Render_NextDisplayListCmd();
                                    gfx->w0 = 0xFC119623U;
                                    gfx->w1 = 0xFF2FFFFFU;
                                    gfx = Render_NextDisplayListCmd();
                                    gfx->w0 = 0xE3001001U;
                                    gfx->w1 = 0x8000U;
                                    Render_DrawHudSpriteScaled((s32)(pos_x_f + 1.0f), (s32)(pos_y_f + 1.0f), cmd);
                                }
                            }
                            gfx = Render_NextDisplayListCmd();
                            gfx->w0 = 0xFA000000U;
                            gfx->w1 = cmd_word;
                            gfx = Render_NextDisplayListCmd();
                            gfx->w0 = 0xFB000000U;
                            gfx->w1 = env_word & 0xFFFFFF00U;
                            if ((cmd->pass_bits & 3U) == 1U) {
                                Render_DrawHudSpriteScaled(pos_x, pos_y, cmd);
                            } else {
                                Render_DrawHudSprite(pos_x, pos_y, cmd);
                            }
                        }
                    }
                }
            }
            cmd = cmd->chain_next;
        } while (cmd != NULL);
    }

    if (gRender_DrawViewportFrame_Buffer[0] == 0) {
        RenderGfxCmd *gfx = Render_NextDisplayListCmd();
        gfx->w0 = 0xE3001201U;
        gfx->w1 = 0x2000U;
    }
}

void Render_AllocScratchRoot(void) {
    Render_AllocScratchRootPtr();
}
