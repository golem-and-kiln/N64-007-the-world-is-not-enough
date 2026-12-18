/* Modular unit boot/model_render: ModelRender_PushMatrixAndShadow, ModelRender_SubmitGbiState, ModelRender_DrawActor and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

static void ModelRender_ApplyLitTintPass(Actor *actor, Room *room, Camera *camera, s8 is_reflection,
                                         s32 use_dynamic_color_trace);
static void ModelRender_EmitLitOrAlphaCombiner(Actor *actor, u32 target_comb_mode, u32 state_id);
static void ModelRender_SetCombinerState(u32 state_id);
static void ModelRender_SetGeometryDl(u32 dl_mode_id, void *dl_ptr);

static void ModelRender_SetCombinerState(u32 state_id) {
    gRender_DrawFrameScene_State_2 = (s32)state_id;
}

static void ModelRender_SetGeometryDl(u32 dl_mode_id, void *dl_ptr) {
    if ((u32)gRender_DrawFrameScene_Flag_2 != dl_mode_id) {
        gRender_DrawFrameScene_Flag_2 = (s32)dl_mode_id;
        Render_PushGfxCmd(0xDE000000U, (u32)(uintptr_t)dl_ptr);
    }
}

static void ModelRender_EmitLitOrAlphaCombiner(Actor *actor, u32 target_comb_mode, u32 state_id) {
    if ((u32)gRender_DrawFrameScene_State_2 != state_id) {
        u32 cam_flags = target_comb_mode & 7U;

        gRender_DrawFrameScene_State_2 = (s32)state_id;
        (void)actor;
        if (cam_flags == 1U) {
            Render_PushGfxCmd(0xFC409681U, 0x332DFEFFU);
        } else if (cam_flags == 2U || cam_flags == 4U) {
            Render_PushGfxCmd(0xFC119623U, 0xFF2EFF7FU);
        }
    }
}

static void ModelRender_ApplyLitTintPass(Actor *actor, Room *room, Camera *camera, s8 is_reflection,
                                         s32 use_dynamic_color_trace) {
    u8 r = 0;
    u8 g = 0;
    u8 b = 0;
    u8 out_r;
    u8 out_g;
    u8 out_b;
    u32 alpha_byte;
    u32 rgba;
    void *dl_cursor = (OpaquePtr)(uintptr_t)(u32)(gCamera_MainDlCmd);

    if (use_dynamic_color_trace != 0) {
        Actor *trace_target = actor;

        if (actor->flags & ACTOR_FLAG_ORTHO_SCREEN_SPACE) {
            trace_target = actor->parent;
        }
        Combat_TraceSurfaceImpact(trace_target, &r, &g, &b);
        actor->tint_r = (u8)(actor->tint_r + ((r >> 1) - (actor->tint_r >> 1)));
        actor->tint_g = (u8)(actor->tint_g + ((g >> 1) - (actor->tint_g >> 1)));
        actor->tint_b = (u8)(actor->tint_b + ((b >> 1) - (actor->tint_b >> 1)));
        alpha_byte = (u32)(actor->alpha >> 1);
    } else {
        alpha_byte = (u32)actor->alpha;
    }

    out_r = (u8)(((u32)actor->tint_r * (u32)room->lighting->light_r) >> 8);
    out_g = (u8)(((u32)actor->tint_g * (u32)room->lighting->light_g) >> 8);
    out_b = (u8)(((u32)actor->tint_b * (u32)room->lighting->light_b) >> 8);
    rgba = ((u32)out_r << 24) | ((u32)out_g << 16) | ((u32)out_b << 8) | alpha_byte;

    Render_PushGfxCmdAt(&dl_cursor, 0xFA000000U, rgba);
    gCamera_MainDlCmd = (s32)(uintptr_t)(dl_cursor);
    Anim_BuildActorBoneMatrices(actor, camera, NULL, 0, 0, (u8)is_reflection);
}

void ModelRender_PushMatrixAndShadow(void *model_ptr) {
    ModelEntry *model = model_ptr;
    void *raw_mtx = &gCamera_ScratchMatrixA;
    Mtx4f *mtx = raw_mtx;
    void *mtx_out = (OpaquePtr)(uintptr_t)(u32)(gModelRender_DrawActor_State_13);

    guMtxF2L(mtx->m, mtx_out);
    Render_PushGfxCmd(0xDA380003U, (u32)((uintptr_t)mtx_out - 0x80000000U));
    ModelRender_SubmitDlAtS32(model, &gCamera_MainDlCmd);
}

u32 ModelRender_SubmitGbiState(void *dl_ctx, u8 state_id, s32 flags) {
    Camera *cam = dl_ctx;
    s8 use_alt_mat = (s8)flags;

    switch ((ActorDrawStateId)state_id) {
        case ACTOR_DRAW_STATE_ENV_A:
        case ACTOR_DRAW_STATE_SKY_A:
        case ACTOR_DRAW_STATE_MATTE_A:
            if (gModelRender_SubmitGbiState_Flag != 1) {
                gModelRender_SubmitGbiState_Flag = 1;
                Render_PushGfxCmd(0xE2001E01U, 0U);
            }
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            break;

        case ACTOR_DRAW_STATE_BLEND_C:
            if (gModelRender_SubmitGbiState_Flag != 2) {
                gModelRender_SubmitGbiState_Flag = 2;
                Render_PushGfxCmd(0xE2001E01U, 3U);
            }
            Render_SetCycleType(cam, 2);
            break;

        case ACTOR_DRAW_STATE_ENV_B:
        case ACTOR_DRAW_STATE_SKY_B:
        case ACTOR_DRAW_STATE_SOLID_A:
        case ACTOR_DRAW_STATE_SOLID_B:
        case ACTOR_DRAW_STATE_DECAL_A:
        case ACTOR_DRAW_STATE_SKY_C:
        case ACTOR_DRAW_STATE_ALPHA_A:
        case ACTOR_DRAW_STATE_ALPHA_B:
        case ACTOR_DRAW_STATE_GLASS_A:
        case ACTOR_DRAW_STATE_GLASS_B:
        case ACTOR_DRAW_STATE_MATTE_B:
            if (gModelRender_SubmitGbiState_Flag != 1) {
                gModelRender_SubmitGbiState_Flag = 1;
                Render_PushGfxCmd(0xE2001E01U, 0U);
            }
            Render_SetCycleType(cam, 2);
            break;

        case ACTOR_DRAW_STATE_SKIP:
        default:
            break;
    }

    switch ((ActorDrawStateId)state_id) {
        case ACTOR_DRAW_STATE_ENV_A:
        case ACTOR_DRAW_STATE_SKY_A:
            if (use_alt_mat != 0) {
                ModelRender_SetGeometryDl(3, &gModelRender_SubmitGbiState_Block_3);
            } else if (gRender_DrawFrameScene_Flag_2 != 0) {
                gRender_DrawFrameScene_Flag_2 = 0;
                if (cam->render_flags & (CAMERA_FLAG_FOG_ALPHA | CAMERA_FLAG_LIGHT_TINT)) {
                    Render_PushGfxCmd(0xDE000000U, (u32)(uintptr_t)&gModelRender_SubmitGbiState_Block_1);
                } else {
                    Render_PushGfxCmd(0xDE000000U, (u32)(uintptr_t)&gModelRender_SubmitGbiState_Block_5);
                }
            }
            if (gRender_DrawFrameScene_State_2 != 1) {
                ModelRender_SetCombinerState(1);
                if (!(cam->render_flags & (CAMERA_FLAG_FOG_ALPHA | CAMERA_FLAG_LIGHT_TINT))) {
                    Render_PushGfxCmd(0xFC40FE03U, 0xFF0FF37FU);
                } else {
                    Render_PushGfxCmd(0xFC40FE03U, 0xFFFFF378U);
                }
            }
            break;

        case ACTOR_DRAW_STATE_MATTE_A:
            if (use_alt_mat == 0) {
                ModelRender_SetGeometryDl(1, &gModelRender_SubmitGbiState_Block_2);
            }
            if (gRender_DrawFrameScene_State_2 != 1) {
                ModelRender_SetCombinerState(1);
                if (!(cam->render_flags & (CAMERA_FLAG_FOG_ALPHA | CAMERA_FLAG_LIGHT_TINT))) {
                    Render_PushGfxCmd(0xFC40FE03U, 0xFF0FF37FU);
                } else {
                    Render_PushGfxCmd(0xFC40FE03U, 0xFFFFF378U);
                }
            }
            break;

        case ACTOR_DRAW_STATE_ENV_B:
        case ACTOR_DRAW_STATE_SKY_B:
            ModelRender_SetGeometryDl(8, &gModelRender_SubmitGbiState_Block_4);
            if (gRender_DrawFrameScene_State_2 != 4) {
                u32 mode = cam->render_flags & 7U;
                ModelRender_SetCombinerState(4);
                if (mode == 1U) {
                    Render_PushGfxCmd(0xFC121824U, 0xFF33FFFFU);
                } else if (mode == 2U || mode == 4U) {
                    Render_PushGfxCmd(0xFC119823U, 0xFF32FF7FU);
                }
            }
            break;

        case ACTOR_DRAW_STATE_BLEND_C:
            ModelRender_SetGeometryDl(8, &gModelRender_SubmitGbiState_Block_4);
            if (gRender_DrawFrameScene_State_2 != 4) {
                u32 mode = cam->render_flags & 7U;
                ModelRender_SetCombinerState(4);
                if (mode == 1U) {
                    Render_PushGfxCmd(0xFC121824U, 0xFF33FFFFU);
                } else if (mode == 2U || mode == 4U) {
                    Render_PushGfxCmd(0xFC119823U, 0xFF32FF7FU);
                }
            }
            break;

        case ACTOR_DRAW_STATE_SOLID_A:
        case ACTOR_DRAW_STATE_SOLID_B:
            ModelRender_SetGeometryDl(8, &gModelRender_SubmitGbiState_Block_4);
            ModelRender_EmitLitOrAlphaCombiner(NULL, cam->render_flags, 3);
            break;

        case ACTOR_DRAW_STATE_DECAL_A:
            ModelRender_SetGeometryDl(6, &gModelRender_SubmitGbiState_Block_8);
            if (gRender_DrawFrameScene_State_2 != 6) {
                ModelRender_SetCombinerState(6);
                Render_PushGfxCmd(0xFC40C203U, 0xFF0FFF7FU);
            }
            break;

        case ACTOR_DRAW_STATE_SKY_C:
            ModelRender_SetGeometryDl(8, &gModelRender_SubmitGbiState_Block_4);
            if (gRender_DrawFrameScene_State_2 != 4) {
                u32 mode = cam->render_flags & 7U;
                ModelRender_SetCombinerState(4);
                if (mode == 1U) {
                    Render_PushGfxCmd(0xFC121824U, 0xFF33FFFFU);
                } else if (mode == 2U || mode == 4U) {
                    Render_PushGfxCmd(0xFC119823U, 0xFF32FF7FU);
                }
            }
            break;

        case ACTOR_DRAW_STATE_ALPHA_A:
            ModelRender_SetGeometryDl(9, &gModelRender_SubmitGbiState_Block_6);
            if (gRender_DrawFrameScene_State_2 != 6) {
                ModelRender_SetCombinerState(6);
                Render_PushGfxCmd(0xFC40C203U, 0xFF0FFF7FU);
            }
            break;

        case ACTOR_DRAW_STATE_ALPHA_B:
            ModelRender_SetGeometryDl(8, &gModelRender_SubmitGbiState_Block_4);
            if (gRender_DrawFrameScene_State_2 != 6) {
                ModelRender_SetCombinerState(6);
                Render_PushGfxCmd(0xFC40C203U, 0xFF0FFF7FU);
            }
            break;

        case ACTOR_DRAW_STATE_GLASS_A:
            ModelRender_SetGeometryDl(0xD, &gModelRender_SubmitGbiState_Block_7);
            if (gRender_DrawFrameScene_State_2 != 6) {
                ModelRender_SetCombinerState(6);
                Render_PushGfxCmd(0xFC40C203U, 0xFF0FFF7FU);
            }
            break;

        case ACTOR_DRAW_STATE_MATTE_B:
            ModelRender_SetGeometryDl(0x10, &gModelRender_SubmitGbiState_Block_7);
            if (gRender_DrawFrameScene_State_2 != 6) {
                ModelRender_SetCombinerState(6);
                Render_PushGfxCmd(0xFC40C203U, 0xFF0FFF7FU);
            }
            break;

        case ACTOR_DRAW_STATE_GLASS_B:
            ModelRender_SetGeometryDl(0xA, &gModelRender_SubmitGbiState_Block_8);
            ModelRender_EmitLitOrAlphaCombiner(NULL, cam->render_flags, 3);
            break;

        case ACTOR_DRAW_STATE_NONE:
        case ACTOR_DRAW_STATE_SKIP:
        default:
            break;
    }

    return 0;
}

u32 ModelRender_DrawActor(void *dl_ctx, void *actor_arg, void *camera_mtx, s32 pass_mode) {
    Actor *target_actor = dl_ctx;
    Camera *cam = actor_arg;
    u32 render_flag_mask = (u32)(uintptr_t)camera_mtx;
    s8 is_reflection = (s8)pass_mode;
    Room *room = target_actor->room;
    Actor *parent = target_actor->parent;
    ModelEntry *held_model;
    u8 r = 0;
    u8 g = 0;
    u8 b = 0;

    if ((target_actor->flags & render_flag_mask) == 0U) {
        if (target_actor->flags & ACTOR_FLAG_LIT_SURFACE) {
            Combat_TraceSurfaceImpact(target_actor, &r, &g, &b);
            target_actor->tint_r = (u8)(target_actor->tint_r + ((r >> 1) - (target_actor->tint_r >> 1)));
            target_actor->tint_g = (u8)(target_actor->tint_g + ((g >> 1) - (target_actor->tint_g >> 1)));
            target_actor->tint_b = (u8)(target_actor->tint_b + ((b >> 1) - (target_actor->tint_b >> 1)));
            target_actor->flags &= ~ACTOR_FLAG_VISIBLE_WORLD;
        }
        return 0;
    }

    Player_CheckActorCollision(cam, target_actor);
    ModelRender_SubmitGbiState(cam, target_actor->draw_state, is_reflection);
    held_model = target_actor->held_model;

    if (target_actor->flags & ACTOR_FLAG_LIT_SURFACE) {
        u32 cam_flags;
        u32 hit_r = 0;
        u32 hit_g = 0;
        u32 hit_b = 0;
        s32 do_hit_reaction = 0;

        if (target_actor->flags & ACTOR_FLAG_ORTHO_SCREEN_SPACE) {
            if (gRender_DrawFrameScene_Flag_3 != 1) {
                gRender_DrawFrameScene_Flag_3 = 1;
                Camera_BindOrthoProjection();
            }
        } else if (gRender_DrawFrameScene_Flag_3 != 0) {
            gRender_DrawFrameScene_Flag_3 = 0;
            Camera_BindWorldProjection();
        }

        cam_flags = cam->render_flags;
        if (cam_flags & CAMERA_FLAG_LIGHT_TINT) {
            if (target_actor->flags & ACTOR_FLAG_DYNAMIC_LIGHT) {
                u32 env_rgba;
                u32 prim_rgba;

                Combat_TraceSurfaceImpact(target_actor, &r, &g, &b);
                target_actor->tint_r = (u8)(target_actor->tint_r + ((r >> 1) - (target_actor->tint_r >> 1)));
                target_actor->tint_g = (u8)(target_actor->tint_g + ((g >> 1) - (target_actor->tint_g >> 1)));
                target_actor->tint_b = (u8)(target_actor->tint_b + ((b >> 1) - (target_actor->tint_b >> 1)));

                env_rgba = ((u32)gModelRender_DrawActor_State_4 << 24) | ((u32)gModelRender_DrawActor_State_5 << 16) |
                           ((u32)gModelRender_DrawActor_State_3 << 8) | (u32)target_actor->alpha;
                prim_rgba = ((u32)gModelRender_DrawActor_State_10 << 24) | ((u32)gModelRender_DrawActor_State_12 << 16) |
                            ((u32)gModelRender_DrawActor_State_6 << 8) | 0xFFU;

                Render_PushGfxCmd(0xFA000000U, env_rgba);
                Render_PushGfxCmd(0xFB000000U, prim_rgba);
                Anim_BuildActorBoneMatrices(target_actor, cam, NULL, 0, 0, (u8)is_reflection);
                Render_PushGfxCmd(0xFB000000U,
                                  ((u32)cam->tint_r << 24) | ((u32)cam->tint_g << 16) |
                                      ((u32)cam->tint_b << 8) | 0xFFU);

                if (is_reflection == 0 && target_actor->alpha == 0xFF && gRender_DrawFrameScene_State_5 < 0xA) {
                    hit_r = r;
                    hit_g = g;
                    hit_b = b;
                    do_hit_reaction = 1;
                }
            }
        } else if (cam_flags & CAMERA_FLAG_ALPHA_HALF) {
            if (target_actor->flags & ACTOR_FLAG_DYNAMIC_LIGHT) {
                u32 env_rgba;
                u32 prim_rgba;

                Combat_TraceSurfaceImpact(target_actor, &r, &g, &b);
                target_actor->tint_r = (u8)(target_actor->tint_r + ((r >> 1) - (target_actor->tint_r >> 1)));
                target_actor->tint_g = (u8)(target_actor->tint_g + ((g >> 1) - (target_actor->tint_g >> 1)));
                target_actor->tint_b = (u8)(target_actor->tint_b + ((b >> 1) - (target_actor->tint_b >> 1)));

                env_rgba = ((u32)((target_actor->tint_r * room->lighting->light_r) >> 8) << 24) |
                           ((u32)((target_actor->tint_g * room->lighting->light_g) >> 8) << 16) |
                           ((u32)((target_actor->tint_b * room->lighting->light_b) >> 8) << 8) |
                           (u32)target_actor->alpha;
                prim_rgba = ((u32)gModelRender_DrawActor_State_11 << 24) | ((u32)gModelRender_DrawActor_State_1 << 16) |
                            ((u32)gModelRender_DrawActor_State_7 << 8) | 0xFFU;
                (void)gModelRender_DrawActor_State_8;
                (void)gModelRender_DrawActor_State_9;
                (void)gModelRender_DrawActor_State_2;

                env_rgba = ((u32)((gModelRender_DrawActor_State_8 << 24) | (gModelRender_DrawActor_State_9 << 16) |
                                  (gModelRender_DrawActor_State_2 << 8)) |
                            (u32)target_actor->alpha);

                Render_PushGfxCmd(0xFA000000U, env_rgba);
                Render_PushGfxCmd(0xFB000000U, prim_rgba);
                Anim_BuildActorBoneMatrices(target_actor, cam, NULL, 0, 0, (u8)is_reflection);
                Render_PushGfxCmd(0xFB000000U,
                                  ((u32)cam->tint_r << 24) | ((u32)cam->tint_g << 16) |
                                      ((u32)cam->tint_b << 8) | 0xFFU);

                if (is_reflection == 0 && target_actor->alpha == 0xFF && gRender_DrawFrameScene_State_5 < 0xA) {
                    hit_r = r;
                    hit_g = g;
                    hit_b = b;
                    do_hit_reaction = 1;
                }
            }
        } else {
            ModelRender_ApplyLitTintPass(target_actor, room, cam, is_reflection,
                                         (target_actor->flags & ACTOR_FLAG_DYNAMIC_LIGHT) ? 1 : 0);
            if (is_reflection == 0 && (target_actor->flags & ACTOR_FLAG_DYNAMIC_LIGHT) &&
                gRender_DrawFrameScene_State_5 < 0xA) {
                hit_r = ((u32)r * target_actor->alpha) >> 8;
                hit_g = ((u32)g * target_actor->alpha) >> 8;
                hit_b = ((u32)b * target_actor->alpha) >> 8;
                do_hit_reaction = 1;
            }
        }

        if (do_hit_reaction != 0) {
            gRender_DrawFrameScene_State_5++;
            (void)hit_g;
            (void)hit_b;
            Combat_ProcessActorHitReaction(target_actor, (OpaquePtr)(uintptr_t)((uintptr_t)hit_r));
        }
    } else if (held_model != NULL) {
        u32 col_r;
        u32 col_g;
        u32 col_b;
        u32 cam_flags;
        s32 pool_idx;
        u8 *mtx_pool_bytes;
        RenderFrameWorkArea *work = (OpaquePtr)(uintptr_t)(u32)(gCamera_FrameContext);

        if (target_actor->flags & ACTOR_FLAG_DYNAMIC_LIGHT) {
            Combat_TraceSurfaceImpact(parent, &r, &g, &b);
            col_r = r;
            col_g = g;
            col_b = b;
        } else if (target_actor->flags & ACTOR_FLAG_STATIC_TINT) {
            col_r = target_actor->tint_r;
            col_g = target_actor->tint_g;
            col_b = target_actor->tint_b;
        } else {
            col_r = ((u32)target_actor->tint_r * room->lighting->light_r) >> 8;
            col_g = ((u32)target_actor->tint_g * room->lighting->light_g) >> 8;
            col_b = ((u32)target_actor->tint_b * room->lighting->light_b) >> 8;
        }

        cam_flags = cam->render_flags;
        if (cam_flags & CAMERA_FLAG_LIGHT_TINT) {
            u32 avg = (col_r + col_g + col_b) / 3U;
            u32 out_r = ((avg * gModelRender_DrawActor_Buffer_3[0]) >> 8) & 0xFFU;
            u32 out_g = ((avg * gModelRender_DrawActor_Buffer_2[0]) >> 8) & 0xFFU;
            u32 out_b = ((avg * gModelRender_DrawActor_Buffer_1[0]) >> 8) & 0xFFU;

            Render_PushGfxCmd(0xFA000000U,
                              (out_r << 24) | (out_g << 16) | (out_b << 8) | target_actor->alpha);
        } else if (cam_flags & CAMERA_FLAG_FOG_ALPHA) {
            Render_PushGfxCmd(0xFA000000U,
                              (col_r << 24) | (col_g << 16) | (col_b << 8) | target_actor->alpha);
        } else if (cam_flags & CAMERA_FLAG_ALPHA_HALF) {
            Render_PushGfxCmd(0xFA000000U, (col_r << 24) | (col_g << 16) | (col_b << 8) | 0x80U);
        }

        if (target_actor->flags & ACTOR_FLAG_ORTHO_SCREEN_SPACE) {
            if (gRender_DrawFrameScene_Flag_3 != 1) {
                gRender_DrawFrameScene_Flag_3 = 1;
                Camera_BindOrthoProjection();
            }
            if ((u32)gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
                pool_idx = gAngle_Diff12Bit_State_2 + 1;
                gAngle_Diff12Bit_State_2 = pool_idx;
                mtx_pool_bytes = work->mtx_pool;
                gModelRender_DrawActor_State_13 = (u32)(uintptr_t)(&mtx_pool_bytes[pool_idx << 6]);

                if (target_actor->flags & ACTOR_FLAG_MINIATURE_SCALE) {
                    Matrix_BuildActorTransformF(target_actor, 0.015625f);
                    gModelRender_DrawActor_Value_3 *= target_actor->scale;
                    gModelRender_DrawActor_Value_4 *= target_actor->scale;
                    gModelRender_DrawActor_Value_5 *= target_actor->scale;
                } else {
                    Matrix_BuildActorTransformF(target_actor, target_actor->scale);
                }

                if (target_actor->flags & ACTOR_FLAG_REFLECTION_PASS) {
                    gCamera_ScratchMatrixA = -gCamera_ScratchMatrixA;
                    gModelRender_DrawActor_Value_1 = -gModelRender_DrawActor_Value_1;
                    gModelRender_DrawActor_Value_2 = -gModelRender_DrawActor_Value_2;
                    if (gRender_DrawFrameScene_Flag_2 != 0xB) {
                        gRender_DrawFrameScene_Flag_2 = 0xB;
                        Render_PushGfxCmd(0xDE000000U, (u32)(uintptr_t)&gModelRender_DrawActor_Block);
                    }
                }
                ModelRender_PushMatrixAndShadow(held_model);
                if (target_actor->flags & ACTOR_FLAG_REFLECTION_PASS) {
                    Render_PushGfxCmd(0xD9FFFDFFU, 0U);
                    Render_PushGfxCmd(0xD9FFFFFFU, 0x400U);
                }
            }
        } else if ((u32)gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
            ActorDrawStateId draw_state = (ActorDrawStateId)target_actor->draw_state;

            pool_idx = gAngle_Diff12Bit_State_2 + 1;
            gAngle_Diff12Bit_State_2 = pool_idx;
            mtx_pool_bytes = work->mtx_pool;
            gModelRender_DrawActor_State_13 = (u32)(uintptr_t)(&mtx_pool_bytes[pool_idx << 6]);

            if (draw_state == ACTOR_DRAW_STATE_SKY_A || draw_state == ACTOR_DRAW_STATE_SKY_B ||
                draw_state == ACTOR_DRAW_STATE_SOLID_B || draw_state == ACTOR_DRAW_STATE_SKY_C) {
                Vec3f rel;
                void *raw_mtx = &gCamera_ScratchMatrixA;
                Mtx4f *mtx = raw_mtx;

                if (gRender_DrawFrameScene_Flag_3 != 2) {
                    gRender_DrawFrameScene_Flag_3 = 2;
                    Camera_BindSkyProjection();
                }
                rel.x = target_actor->pos.x - cam->pos.x;
                rel.y = target_actor->pos.y - cam->pos.y;
                rel.z = target_actor->pos.z - cam->pos.z;
                Math_Matrix3x3TransformVec3InPlace(cam->inv_view_mtx, &rel);
                guPositionF(mtx->m, 0.0f, 0.0f, target_actor->rot.z * 0.087890625f,
                            target_actor->scale, rel.x * 64.0f, rel.y * 64.0f, rel.z * 64.0f);
                ModelRender_PushMatrixAndShadow(held_model);
            } else {
                if (gRender_DrawFrameScene_Flag_3 != 0) {
                    gRender_DrawFrameScene_Flag_3 = 0;
                    Camera_BindWorldProjection();
                }
                if (target_actor->flags & ACTOR_FLAG_CUTSCENE_TRACK) {
                    Matrix_LoadCutsceneBoneF(target_actor);
                } else if (is_reflection != 0) {
                    Matrix_BuildReflectionTransformF(target_actor, room);
                } else if (target_actor->flags & ACTOR_FLAG_MINIATURE_SCALE) {
                    Matrix_BuildActorTransformF(target_actor, 0.015625f);
                    gModelRender_DrawActor_Value_3 *= target_actor->scale;
                    gModelRender_DrawActor_Value_4 *= target_actor->scale;
                    gModelRender_DrawActor_Value_5 *= target_actor->scale;
                } else {
                    Matrix_BuildActorTransformF(target_actor, target_actor->scale);
                }
                ModelRender_PushMatrixAndShadow(held_model);
            }
        }
    }

    if (target_actor->draw_state == ACTOR_DRAW_STATE_BLEND_C && gModelRender_SubmitGbiState_Flag != 1) {
        gModelRender_SubmitGbiState_Flag = 1;
        Render_PushGfxCmd(0xE2001E01U, 0U);
    }

    return 0;
}

void ModelRender_DrawHeldProp(void *dl_ctx, void *actor_arg, void *camera_mtx, void *model_data, s32 pass_mode) {
    Room *plane_ctx = dl_ctx;
    Actor *target_actor = actor_arg;
    Camera *cam = camera_mtx;
    s8 is_reflection = (s8)pass_mode;
    ModelEntry *held_model = target_actor->held_model;

    (void)model_data;

    if (held_model != NULL && (u32)gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
        ActorDrawStateId draw_state = (ActorDrawStateId)target_actor->draw_state;

        if (draw_state != ACTOR_DRAW_STATE_SKIP) {
            RenderFrameWorkArea *work = (OpaquePtr)(uintptr_t)(u32)(gCamera_FrameContext);
            u8 *mtx_pool_bytes = work->mtx_pool;
            s32 pool_idx;

            ModelRender_SubmitGbiState(cam, (u8)draw_state, 0);
            pool_idx = gAngle_Diff12Bit_State_2 + 1;
            gAngle_Diff12Bit_State_2 = pool_idx;
            gModelRender_DrawActor_State_13 = (u32)(uintptr_t)(&mtx_pool_bytes[pool_idx << 6]);

            if (target_actor->flags & ACTOR_FLAG_CUTSCENE_TRACK) {
                Matrix_LoadCutsceneBoneF(target_actor);
            } else if (is_reflection != 0) {
                Matrix_BuildReflectionTransformF(target_actor, plane_ctx);
            } else {
                Matrix_BuildActorTransformF(target_actor, target_actor->scale);
            }
            ModelRender_PushMatrixAndShadow(held_model);
        }
    }
}
