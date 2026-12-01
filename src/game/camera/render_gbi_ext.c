/* Modular unit camera/render_gbi_ext: Render_SubmitSkinnedMesh, Render_ResetHudSpriteState, Render_EmitHudQuad and helpers. */

#include "game_api.h"
#include "camera/camera_and_gbi.h"

static void Render_DrawHudGlyphQuad(s32 base_x, s32 base_y, s32 cur_x, s32 cur_y, const FontGlyphEntry *glyph, s32 *prev_x_cursor);
static void Render_DrawHudSpriteTiles(s32 offset_x, s32 offset_y, const HudSpriteElem *sprite, s32 tex_fmt, s32 is_8bit_tile);
static void Render_EmitHudQuadTileCommands(GbiCmd **dl_cursor, s32 tex_data, s32 tex_fmt_shift, s32 clamp_mode, u32 width, u32 timg_hi_4b, u32 timg_hi_8b, u32 src_u, u32 src_v, u32 src_u_end, u32 src_v_end, s32 dst_x, s32 dst_y, s32 dst_x_end, s32 dst_y_end, f32 frac_s, f32 frac_t);
static void Render_LoadSkinnedBeamTriVertices(SkinnedBeamVertex *dst, const u8 *indices, const GbiVertex *vtx_pool, const TwineMatrix3f *rot_mtx, const Vec3f *offset, s32 has_rot, s32 has_offset);
static void Render_SetupHudFontTexture(const MaterialTextureEntry *font_tex);
static f64 Render_U32ToF64WithBias(s32 val, f64 bias);

static void Render_LoadSkinnedBeamTriVertices(SkinnedBeamVertex *dst, const u8 *indices, const GbiVertex *vtx_pool, const TwineMatrix3f *rot_mtx, const Vec3f *offset, s32 has_rot, s32 has_offset) {
    u32 i;

    for (i = 0U; i < 3U; i++) {
        const GbiVertex *src = &vtx_pool[indices[i]];
        const u8 *rgba = Camera_U32AsBytes((u32)(uintptr_t)(&src->color_rgba));

        dst[i].x = (f32)src->x * 0.015625f;
        dst[i].y = (f32)src->y * 0.015625f;
        dst[i].z = (f32)src->z * 0.015625f;
        Camera_ReadGbiVertexUv(src, &dst[i].u, &dst[i].v);
        dst[i].r = (f32)rgba[0];
        dst[i].g = (f32)rgba[1];
        dst[i].b = (f32)rgba[2];
        dst[i].a = (f32)rgba[3];

        if (has_rot != 0) {
            Math_Matrix3x3TransformVec3InPlace(Camera_ConstToVoidPtr(rot_mtx), &dst[i]);
        }
        if (has_offset != 0) {
            dst[i].x += offset->x;
            dst[i].y += offset->y;
            dst[i].z += offset->z;
        }
    }
}

void Render_SubmitSkinnedMesh(void **visual_slot, s32 bone_state, void *actor, void *camera, s32 alpha_override) {
    Vec3f *offset = actor;
    Vec3f *euler_f = camera;
    const GbiCmd *dl;
    const GbiVertex *vtx_pool = NULL;
    TwineMatrix3f rot_mtx;
    Vec3s euler_s;
    SkinnedBeamVertex verts[6];
    u8 indices[6];
    u8 done = 0U;
    s32 subdivide = (s32)(s8)alpha_override;

    if ((*visual_slot != NULL) || (ModelAsset_BuildDisplayList(visual_slot), *visual_slot != NULL)) {
        dl = Camera_VoidPtrToGbiCmd(*visual_slot);
        if (euler_f != NULL) {
            euler_s.x = (s16)(s32)euler_f->x;
            euler_s.y = (s16)(s32)euler_f->y;
            euler_s.z = (s16)(s32)euler_f->z;
            Math_Matrix3x3FromEulerZYX(&euler_s, &rot_mtx);
        }

        while (done == 0U) {
            switch ((GbiSkinnedOpcode)(dl->hi & 0xFF000000U)) {
            case GBI_OP_VTX:
                vtx_pool = Camera_PhysToK0Vertices(dl->lo);
                break;
            case GBI_OP_TRI2:
                indices[3] = (u8)((dl->lo >> 17) & 0x7FU);
                indices[4] = (u8)((dl->lo & 0xFF00U) >> 9);
                indices[5] = (u8)((dl->lo & 0xFFU) >> 1);
                Render_LoadSkinnedBeamTriVertices(&verts[3], &indices[3], vtx_pool, &rot_mtx, offset, euler_f != NULL, offset != NULL);
                if (subdivide != 0) {
                    Beam_SubdivideSegment(0.0f, (f32 *)&verts[3], (f32 *)&verts[4], (f32 *)&verts[5], visual_slot, bone_state);
                } else {
                    Beam_SpawnTracer((f32 *)&verts[3], (f32 *)&verts[4], (f32 *)&verts[5], visual_slot, bone_state);
                }
                indices[0] = (u8)((dl->hi >> 17) & 0x7FU);
                indices[1] = (u8)((dl->hi & 0xFF00U) >> 9);
                indices[2] = (u8)((dl->hi & 0xFFU) >> 1);
                Render_LoadSkinnedBeamTriVertices(&verts[0], &indices[0], vtx_pool, &rot_mtx, offset, euler_f != NULL, offset != NULL);
                if (subdivide != 0) {
                    Beam_SubdivideSegment(0.0f, (f32 *)&verts[0], (f32 *)&verts[1], (f32 *)&verts[2], visual_slot, bone_state);
                } else {
                    Beam_SpawnTracer((f32 *)&verts[0], (f32 *)&verts[1], (f32 *)&verts[2], visual_slot, bone_state);
                }
                break;
            case GBI_OP_TRI1_RAW_LOW:
                indices[0] = (u8)((dl->hi >> 17) & 0x7FU);
                indices[1] = (u8)((dl->hi & 0xFF00U) >> 9);
                indices[2] = (u8)((dl->hi & 0xFFU) >> 1);
                Render_LoadSkinnedBeamTriVertices(&verts[0], &indices[0], vtx_pool, &rot_mtx, offset, euler_f != NULL, offset != NULL);
                if (subdivide != 0) {
                    Beam_SubdivideSegment(0.0f, (f32 *)&verts[0], (f32 *)&verts[1], (f32 *)&verts[2], visual_slot, bone_state);
                } else {
                    Beam_SpawnTracer((f32 *)&verts[0], (f32 *)&verts[1], (f32 *)&verts[2], visual_slot, bone_state);
                }
                break;
            case GBI_OP_ENDDL:
                done = 1U;
                break;
            default:
                break;
            }
            dl++;
        }
    }
}

void Render_ResetHudSpriteState(void) {
    GbiCmd *dl = Camera_AllocMainDlCmd(1U);

    gRender_DrawViewportFrame_Buffer[0] = 0;
    gRender_DrawHudSprite_Buffer[0] = 1;
    dl->hi = 0xDE000000U;
    dl->lo = (u32)(uintptr_t)(&gRender_ResetHudSpriteState_Block);
}

static void Render_EmitHudQuadTileCommands(GbiCmd **dl_cursor, s32 tex_data, s32 tex_fmt_shift, s32 clamp_mode, u32 width, u32 timg_hi_4b, u32 timg_hi_8b, u32 src_u, u32 src_v, u32 src_u_end, u32 src_v_end, s32 dst_x, s32 dst_y, s32 dst_x_end, s32 dst_y_end, f32 frac_s, f32 frac_t) {
    GbiCmd *cmd = *dl_cursor;
    u32 u0 = (src_u > 0U) ? (src_u - 1U) : 0U;
    u32 v0 = (src_v > 0U) ? (src_v - 1U) : 0U;
    u32 v0_fp = (v0 * 4U) & 0xFFFU;
    u32 v1_fp = (src_v_end * 4U) & 0xFFFU;

    if (clamp_mode == 0) {
        u32 tile_line = ((((s32)((src_u_end - u0) + 1U) >> 1) + 7) >> 3) & 0x1FFU;

        cmd[0].hi = timg_hi_4b;
        cmd[0].lo = (u32)tex_data;
        cmd[1].hi = (u32)tex_fmt_shift | (tile_line << 9) | 0xF5080000U;
        cmd[1].lo = 0x07080200U;
        cmd[2].hi = 0xE6000000U;
        cmd[2].lo = 0U;
        cmd[3].hi = ((((u0 * 2U) & 0xFFFU) << 12) | v0_fp | 0xF4000000U);
        cmd[3].lo = ((((src_u_end * 2U) & 0xFFFU) << 12) | v1_fp | 0x07000000U);
        cmd[4].hi = 0xE7000000U;
        cmd[4].lo = 0U;
        cmd[5].hi = (u32)tex_fmt_shift | (tile_line << 9) | 0xF5000000U;
        cmd[5].lo = 0x00080200U;
        cmd[6].hi = ((((u0 * 4U) & 0xFFFU) << 12) | v0_fp | 0xF2000000U);
        cmd[6].lo = ((((src_u_end * 4U) & 0xFFFU) << 12) | v1_fp);
    } else {
        u32 tile_line = (((s32)((src_u_end - u0) + 8U) >> 3) & 0x1FFU) << 9;
        u32 set_tile_hi = (u32)tex_fmt_shift | tile_line | 0xF5080000U;
        u32 u0_fp = ((u0 * 4U) & 0xFFFU) << 12;
        u32 u1_fp = ((src_u_end * 4U) & 0xFFFU) << 12;

        cmd[0].hi = timg_hi_8b;
        cmd[0].lo = (u32)tex_data;
        cmd[1].hi = set_tile_hi;
        cmd[1].lo = 0x07080200U;
        cmd[2].hi = 0xE6000000U;
        cmd[2].lo = 0U;
        cmd[3].hi = u0_fp | v0_fp | 0xF4000000U;
        cmd[3].lo = u1_fp | v1_fp | 0x07000000U;
        cmd[4].hi = 0xE7000000U;
        cmd[4].lo = 0U;
        cmd[5].hi = set_tile_hi;
        cmd[5].lo = 0x00080200U;
        cmd[6].hi = u0_fp | v0_fp | 0xF2000000U;
        cmd[6].lo = u1_fp | v1_fp;
    }

    (void)width;
    if (dst_x_end >= 0x141) {
        dst_x_end = 0x140;
    }
    if (dst_y_end >= 0xF1) {
        dst_y_end = 0xF0;
    }

    if (gHud_DrawSplitscreenBorders_Flag != 0) {
        cmd[7].hi = (u32)((((dst_x_end * 4) & 0xFFF) << 12) | ((dst_y_end * 8) & 0xFFF)) | 0xE4000000U;
        cmd[7].lo = (u32)((((dst_x * 4) & 0xFFF) << 12) | ((dst_y * 8) & 0xFFF));
        cmd[8].hi = 0xE1000000U;
        cmd[8].lo = (u32)(((s32)(frac_s * 32.0f) << 16) | ((s32)(frac_t * 32.0f) & 0xFFFF));
        cmd[9].hi = 0xF1000000U;
        cmd[9].lo = 0x04000200U;
    } else {
        cmd[7].hi = (u32)((((dst_x_end * 4) & 0xFFF) << 12) | ((dst_y_end * 4) & 0xFFF)) | 0xE4000000U;
        cmd[7].lo = (u32)((((dst_x * 4) & 0xFFF) << 12) | ((dst_y * 4) & 0xFFF));
        cmd[8].hi = 0xE1000000U;
        cmd[8].lo = (u32)(((s32)(frac_s * 32.0f) << 16) | ((s32)(frac_t * 32.0f) & 0xFFFF));
        cmd[9].hi = 0xF1000000U;
        cmd[9].lo = 0x04000400U;
    }

    *dl_cursor = cmd + 10;
}

void Render_EmitHudQuad(s32 **dl_cursor, s32 tex_data, s32 tex_fmt, s32 clamp_mode, u32 width, s32 height, s32 unused_arg, u32 tex_w, u32 tex_h, u32 u0, u32 v0, u32 v1, f32 pos_x, f32 pos_y) {
    GbiCmd **cmd_cursor = Camera_AsGbiCmdCursor(dl_cursor);
    GbiCmd *cmd = *cmd_cursor;
    u32 tile_w = (u32)unused_arg;
    u32 tile_h = tex_w;
    u32 start_u = tex_h;
    u32 start_v = u0;
    u32 end_u = v0;
    u32 end_v = v1;
    u32 cur_v = start_v;
    s32 cur_y = (s32)pos_y;

    (void)height;

    if (cur_v < end_v) {
        u32 max_u = end_u - 1U;
        u32 max_v = end_v - 1U;
        s32 fmt_shift = (tex_fmt & 7) << 21;
        u32 timg_hi_4b = (u32)fmt_shift | (((width >> 1) - 1U) & 0xFFFU) | 0xFD080000U;
        u32 timg_hi_8b = (u32)fmt_shift | ((width - 1U) & 0xFFFU) | 0xFD080000U;

        do {
            u32 cur_u = start_u;
            s32 cur_x = (s32)pos_x;

            if (cur_u < end_u) {
                f32 frac_t = (f32)((f64)(f32)cur_v + kConstFloat_Camera_2EF0);
                s32 y_limit = cur_y + (s32)(end_v - cur_v);

                do {
                    u32 tile_u_end = cur_u + tile_w;
                    u32 tile_v_end = cur_v + tile_h;
                    f32 frac_s = (f32)((f64)(f32)cur_u + kConstFloat_Camera_2EF0);
                    s32 dst_x_end = cur_x + (s32)tile_w;
                    s32 x_limit = cur_x + (s32)(end_u - cur_u);
                    s32 dst_y_end = cur_y + (s32)tile_h;

                    if (max_u < tile_u_end) {
                        tile_u_end = max_u;
                    }
                    if (max_v < tile_v_end) {
                        tile_v_end = max_v;
                    }
                    if (x_limit < dst_x_end) {
                        dst_x_end = x_limit;
                    }
                    if (y_limit < dst_y_end) {
                        dst_y_end = y_limit;
                    }

                    Render_EmitHudQuadTileCommands(&cmd, tex_data, fmt_shift, clamp_mode, width, timg_hi_4b, timg_hi_8b, cur_u, cur_v, tile_u_end, tile_v_end, cur_x, cur_y, dst_x_end, dst_y_end, frac_s, frac_t);
                    cur_u += tile_w;
                    cur_x += (s32)tile_w;
                } while (cur_u < end_u);
            }
            cur_v += tile_h;
            cur_y += (s32)tile_h;
        } while (cur_v < end_v);
    }

    *cmd_cursor = cmd;
}

static f64 Render_U32ToF64WithBias(s32 val, f64 bias) {
    f64 res = (f64)val;
    if (val < 0) {
        res += bias;
    }
    return res;
}

void Render_EmitTransformedHudQuad(s32 **dl_cursor, s32 tex_data, s32 tex_fmt, s32 clamp_mode, s32 width, s32 height, s32 unused_a, s32 unused_b, s32 unused_c, s32 unused_d, u32 tex_w, u32 tex_h, u32 u0, u32 v0, f32 pos_x, f32 pos_y) {
    GbiCmd **cmd_cursor = Camera_AsGbiCmdCursor(dl_cursor);
    GbiCmd *cmd = *cmd_cursor;
    f64 dst_w_f = Render_U32ToF64WithBias(unused_a, kConstFloat_Camera_2EF8);
    f64 src_w_f = Render_U32ToF64WithBias(width, kConstFloat_Camera_2F00);
    f64 dst_h_f = Render_U32ToF64WithBias(unused_b, kConstFloat_Camera_2F08);
    f64 src_h_f = Render_U32ToF64WithBias(height, kConstFloat_Camera_2F10);
    f64 tile_w_f = Render_U32ToF64WithBias(unused_c, kConstFloat_Camera_2F18);
    f64 tile_h_f = Render_U32ToF64WithBias(unused_d, kConstFloat_Camera_2F20);
    s32 step_x = (s32)((f32)tile_w_f * ((f32)dst_w_f / (f32)src_w_f));
    s32 step_y = (s32)((f32)tile_h_f * ((f32)dst_h_f / (f32)src_h_f));
    u32 tile_w = (u32)unused_c;
    u32 tile_h = (u32)unused_d;
    u32 cur_v = tex_h;
    s32 cur_y = (s32)pos_y;

    if (cur_v < v0) {
        u32 max_u = u0 - 1U;
        u32 max_v = v0 - 1U;
        s32 fmt_shift = (tex_fmt & 7) << 21;
        u32 timg_hi_4b = (u32)fmt_shift | ((((u32)width >> 1) - 1U) & 0xFFFU) | 0xFD080000U;
        u32 timg_hi_8b = (u32)fmt_shift | (((u32)width - 1U) & 0xFFFU) | 0xFD080000U;

        do {
            u32 cur_u = tex_w;
            s32 cur_x = (s32)pos_x;

            if (cur_u < u0) {
                f32 frac_t = (f32)((f64)(f32)cur_v + kConstFloat_Camera_2F28);

                do {
                    u32 tile_u_end = cur_u + tile_w;
                    u32 tile_v_end = cur_v + tile_h;
                    f32 frac_s = (f32)((f64)(f32)cur_u + kConstFloat_Camera_2F28);

                    if (max_u < tile_u_end) {
                        tile_u_end = max_u;
                    }
                    if (max_v < tile_v_end) {
                        tile_v_end = max_v;
                    }

                    Render_EmitHudQuadTileCommands(&cmd, tex_data, fmt_shift, clamp_mode, (u32)width, timg_hi_4b, timg_hi_8b, cur_u, cur_v, tile_u_end, tile_v_end, cur_x, cur_y, cur_x + step_x, cur_y + step_y, frac_s, frac_t);
                    cur_u += tile_w;
                    cur_x += step_x;
                } while (cur_u < u0);
            }
            cur_v += tile_h;
            cur_y += step_y;
        } while (cur_v < v0);
    }

    *cmd_cursor = cmd;
}

static void Render_DrawHudSpriteTiles(s32 offset_x, s32 offset_y, const HudSpriteElem *sprite, s32 tex_fmt, s32 is_8bit_tile) {
    s32 scale_y_base = (gHud_DrawSplitscreenBorders_Flag != 0) ? 0x200 : 0x400;
    s32 dsdx = (0x400 * (s32)sprite->tex_w) / (s32)sprite->draw_w;
    s32 dtdy = (scale_y_base * (s32)sprite->tex_h) / (s32)sprite->draw_h;
    s32 start_s = (s32)sprite->tex_w << 5;
    s32 start_t = 0;
    s32 fmt_shift = tex_fmt << 21;
    GbiCmd *dl;
    u32 tex_w = sprite->tex_w;
    u32 width_div;
    u32 dxt_num;
    u32 texels;
    u32 tile_line;
    u32 tile_cols;
    u32 tile_rows;
    u32 col;
    u32 row;

    if (sprite->flags & 0x80U) {
        dsdx = ~dsdx;
    } else {
        start_s = 0;
    }
    if (sprite->flags & 0x100U) {
        dtdy = ~dtdy;
        start_t = (s32)sprite->tex_h << 5;
    }

    dl = Camera_AllocMainDlCmd(4U);
    dl[0].hi = (u32)fmt_shift | 0xFD100000U;
    dl[0].lo = (u32)sprite->tex_data;
    dl[1].hi = (u32)fmt_shift | 0xF5100000U;
    dl[1].lo = 0x070C0300U;
    dl[2].hi = 0xE6000000U;
    dl[2].lo = 0U;
    dl[3].hi = 0xF3000000U;

    width_div = (is_8bit_tile != 0) ? (tex_w >> 3) : (tex_w >> 4);
    dxt_num = (width_div != 0U) ? (width_div + 0x7FFU) : 0x800U;
    texels = (is_8bit_tile != 0)
        ? ((((tex_w * (u32)sprite->tex_h) + 1U) >> 1) - 1U)
        : ((((tex_w * (u32)sprite->tex_h) + 3U) >> 2) - 1U);
    dl[3].lo = 0x07000000U | Render_ComputeLoadBlockDxtWord(texels, width_div, dxt_num);

    dl = Camera_AllocMainDlCmd(3U);
    dl[0].hi = 0xE7000000U;
    dl[0].lo = 0U;
    tile_line = (is_8bit_tile != 0)
        ? (((s32)(tex_w + 7U) >> 3) & 0x1FFU)
        : (((s32)((tex_w >> 1) + 7U) >> 3) & 0x1FFU);
    dl[1].hi = (u32)fmt_shift | (tile_line << 9) | (is_8bit_tile != 0 ? 0xF5080000U : 0xF5000000U);
    dl[1].lo = 0x000C0300U;
    dl[2].hi = 0xF2000000U;
    dl[2].lo = (u32)(((((s32)tex_w - 1) * 4) & 0xFFF) << 12) | (u32)(((((s32)sprite->tex_h - 1) * 4) & 0xFFF));

    tile_cols = ((u32)sprite->tile_grid >> 4) & 0xFU;
    tile_rows = (u32)sprite->tile_grid & 0xFU;

    for (col = 0U; col < tile_cols; col++) {
        for (row = 0U; row < tile_rows; row++) {
            s32 tile_x = (s32)sprite->pos_x + offset_x + ((s32)sprite->draw_w * (s32)col);
            s32 tile_y = (s32)sprite->pos_y + ((s32)sprite->draw_h * (s32)row);
            s32 tile_x_end = tile_x + (s32)sprite->draw_w;
            s16 dsdx_s16 = (s16)dsdx;
            s16 dtdy_s16 = (s16)dtdy;
            s32 out_s;

            if (gHud_DrawSplitscreenBorders_Flag != 0) {
                s32 dst_y = (sprite->flags & 4U) ? (tile_y + offset_y) : (offset_y + ((tile_y & 0xFFFF) * 2));
                s32 dst_y_end = dst_y + ((s32)sprite->draw_h * 2);
                s16 tx4 = (s16)(tile_x * 4);
                s32 ty4_signed = (s16)(dst_y * 4);
                s32 tx_end4_signed = (s16)(tile_x_end * 4);
                s32 ty_end4_signed = (s16)(dst_y_end * 4);

                dl = Camera_AllocMainDlCmd(2U);
                dl[0].hi = (u32)((((tile_x_end * 4) & (~tx_end4_signed >> 31) & 0xFFC) << 12) |
                                 ((dst_y_end * 4) & (~ty_end4_signed >> 31) & 0xFFC)) | 0xE4000000U;
                dl[0].lo = (u32)((((tile_x * 4) & (~(s32)tx4 >> 31) & 0xFFC) << 12) |
                                 ((dst_y * 4) & (~ty4_signed >> 31) & 0xFFC));
                dl[1].hi = 0xE1000000U;
                if (tx4 < 0) {
                    s32 corr = (s32)(tx4 * dsdx_s16) >> 7;
                    s32 mask = (dsdx_s16 < 0) ? (~corr >> 31) : -(corr < 1);
                    out_s = (start_s - (corr & mask)) << 16;
                } else {
                    out_s = (start_s & 0xFFFF) << 16;
                }
                dl[1].lo = (u32)(out_s | (start_t & 0xFFFF));
            } else {
                s32 dst_y = tile_y + offset_y;
                s32 dst_y_end = dst_y + (s32)sprite->draw_h;
                s32 tx4 = tile_x * 4;
                s32 ty4_signed = (s16)(dst_y * 4);
                s32 tx_end4_signed = (s16)(tile_x_end * 4);
                s32 ty_end4_signed = (s16)(dst_y_end * 4);
                s32 out_t;

                dl = Camera_AllocMainDlCmd(2U);
                dl[0].hi = (u32)((((tile_x_end * 4) & (~tx_end4_signed >> 31) & 0xFFC) << 12) |
                                 ((dst_y_end * 4) & (~ty_end4_signed >> 31) & 0xFFC)) | 0xE4000000U;
                dl[0].lo = (u32)((((tile_x * 4) & (~tx4 >> 31) & 0xFFC) << 12) |
                                 ((dst_y * 4) & (~ty4_signed >> 31) & 0xFFC));
                dl[1].hi = 0xE1000000U;
                if (tx4 < 0) {
                    s32 corr = (s32)(tx4 * dsdx_s16) >> 7;
                    s32 mask = (dsdx_s16 < 0) ? (~corr >> 31) : -(corr < 1);
                    out_s = (start_s - (corr & mask)) << 16;
                } else {
                    out_s = (start_s & 0xFFFF) << 16;
                }
                if ((s32)((((u32)tile_y & 0xFFFFU) + (u32)offset_y) << 2) < 0) {
                    s32 corr = (s32)((s16)(dst_y * 4) * dtdy_s16) >> 7;
                    s32 mask = (dtdy_s16 < 0) ? (~corr >> 31) : -(corr < 1);
                    out_t = (start_t - (corr & mask)) & 0xFFFF;
                } else {
                    out_t = start_t & 0xFFFF;
                }
                dl[1].lo = (u32)(out_s | out_t);
            }

            dl = Camera_AllocMainDlCmd(1U);
            dl->hi = 0xF1000000U;
            dl->lo = (u32)((dsdx << 16) | (dtdy & 0xFFFF));
        }
    }

    dl = Camera_AllocMainDlCmd(1U);
    dl->hi = 0xE8000000U;
    dl->lo = 0U;
}

void Render_DrawHudSprite(s32 offset_x, s32 offset_y, void *sprite_elem) {
    HudSpriteElem *sprite = sprite_elem;

    if ((sprite->text_ptr != 0) || ((sprite->draw_w != 0U) && (sprite->draw_h != 0U))) {
        s32 tex_fmt;
        u32 max_texels;

        if (sprite->flags & 2U) {
            GbiCmd *dl;

            tex_fmt = 4;
            if (sprite->flags & 0x4000U) {
                if (gRender_DrawHudSprite_Buffer[0] == 1) {
                    gRender_DrawHudSprite_Buffer[0] = 0;
                    dl = Camera_AllocMainDlCmd(1U);
                    dl->hi = 0xE200001CU;
                    dl->lo = 0x00504340U;
                }
            } else if (gRender_DrawHudSprite_Buffer[0] == 0) {
                gRender_DrawHudSprite_Buffer[0] = 1;
                dl = Camera_AllocMainDlCmd(1U);
                dl->hi = 0xE200001CU;
                dl->lo = 0x005040C0U;
            }
            dl = Camera_AllocMainDlCmd(2U);
            dl[0].hi = 0xE3001001U;
            dl[0].lo = 0U;
            dl[1].hi = 0xFC30B261U;
            dl[1].lo = 0x5566FF7FU;
            max_texels = 0x2000U;
        } else {
            GbiCmd *dl = Camera_AllocMainDlCmd(8U);

            tex_fmt = 2;
            max_texels = 0x1000U;
            dl[0].hi = 0xFD100000U;
            dl[0].lo = (u32)sprite->palette_data;
            dl[1].hi = 0xE8000000U;
            dl[1].lo = 0U;
            dl[2].hi = 0xF5000100U;
            dl[2].lo = 0x07000000U;
            dl[3].hi = 0xE6000000U;
            dl[3].lo = 0U;
            dl[4].hi = 0xF0000000U;
            dl[4].lo = 0x0703C000U;
            dl[5].hi = 0xE7000000U;
            dl[5].lo = 0U;
            dl[6].hi = 0xE3001001U;
            dl[6].lo = 0x8000U;
            dl[7].hi = 0xFC119623U;
            dl[7].lo = 0xFF2FFFFFU;
        }

        if (max_texels < ((u32)sprite->tex_w * (u32)sprite->tex_h)) {
            s32 *dl_cursor = Camera_S32AsMutS32Ptr(gCamera_MainDlCmd);

            if ((sprite->draw_w == sprite->tex_w) && (sprite->draw_h == sprite->tex_h)) {
                Render_EmitHudQuad(&dl_cursor, sprite->tex_data, tex_fmt, 0, sprite->tex_w, sprite->tex_h, 0x20, 0x40U, 0U, 0U, sprite->tex_w, sprite->tex_h, (f32)(sprite->pos_x + offset_x), (f32)(sprite->pos_y + offset_y));
            } else {
                Render_EmitTransformedHudQuad(&dl_cursor, sprite->tex_data, tex_fmt, 0, sprite->tex_w, sprite->tex_h, sprite->draw_w, sprite->draw_h, 0x20, 0x40, 0U, 0U, sprite->tex_w, sprite->tex_h, (f32)(sprite->pos_x + offset_x), (f32)(sprite->pos_y + offset_y));
            }
            gCamera_MainDlCmd = (s32)(uintptr_t)(dl_cursor);
            return;
        }

        Render_DrawHudSpriteTiles(offset_x, offset_y, sprite, tex_fmt, 0);
    }
}

void Render_DrawHudSpriteScaled(s32 offset_x, s32 offset_y, void *sprite_elem) {
    HudSpriteElem *sprite = sprite_elem;
    s32 tex_fmt;
    u32 max_texels;

    if (sprite->flags & 2U) {
        GbiCmd *dl;

        tex_fmt = 4;
        if (sprite->flags & 0x4000U) {
            if (gRender_DrawHudSprite_Buffer[0] == 1) {
                gRender_DrawHudSprite_Buffer[0] = 0;
                dl = Camera_AllocMainDlCmd(1U);
                dl->hi = 0xE200001CU;
                dl->lo = 0x00504340U;
            }
        } else if (gRender_DrawHudSprite_Buffer[0] == 0) {
            gRender_DrawHudSprite_Buffer[0] = 1;
            dl = Camera_AllocMainDlCmd(1U);
            dl->hi = 0xE200001CU;
            dl->lo = 0x005040C0U;
        }
        dl = Camera_AllocMainDlCmd(2U);
        dl[0].hi = 0xFC30B261U;
        dl[0].lo = 0x5566FF7FU;
        dl[1].hi = 0xE3001001U;
        dl[1].lo = 0U;
        max_texels = 0x1000U;
    } else {
        GbiCmd *dl = Camera_AllocMainDlCmd(8U);

        tex_fmt = 2;
        max_texels = 0x800U;
        dl[0].hi = 0xFC119623U;
        dl[0].lo = 0xFF2FFFFFU;
        dl[1].hi = 0xE3001001U;
        dl[1].lo = 0x8000U;
        dl[2].hi = 0xFD100000U;
        dl[2].lo = (u32)sprite->palette_data;
        dl[3].hi = 0xE8000000U;
        dl[3].lo = 0U;
        dl[4].hi = 0xF5000100U;
        dl[4].lo = 0x07000000U;
        dl[5].hi = 0xE6000000U;
        dl[5].lo = 0U;
        dl[6].hi = 0xF0000000U;
        dl[6].lo = 0x073FC000U;
        dl[7].hi = 0xE7000000U;
        dl[7].lo = 0U;
    }

    if (max_texels < ((u32)sprite->tex_w * (u32)sprite->tex_h)) {
        s32 *dl_cursor = Camera_S32AsMutS32Ptr(gCamera_MainDlCmd);

        if ((sprite->draw_w == sprite->tex_w) && (sprite->draw_h == sprite->tex_h)) {
            Render_EmitHudQuad(&dl_cursor, sprite->tex_data, 2, 1, sprite->tex_w, sprite->tex_h, 0x20, 0x20U, 0U, 0U, sprite->tex_w, sprite->tex_h, (f32)(sprite->pos_x + offset_x), (f32)(sprite->pos_y + offset_y));
        } else {
            Render_EmitTransformedHudQuad(&dl_cursor, sprite->tex_data, 2, 1, sprite->tex_w, sprite->tex_h, sprite->draw_w, sprite->draw_h, 0x20, 0x20, 0U, 0U, sprite->tex_w, sprite->tex_h, (f32)(sprite->pos_x + offset_x), (f32)(sprite->pos_y + offset_y));
        }
        gCamera_MainDlCmd = (s32)(uintptr_t)(dl_cursor);
        return;
    }

    Render_DrawHudSpriteTiles(offset_x, offset_y, sprite, tex_fmt, 1);
}

static void Render_SetupHudFontTexture(const MaterialTextureEntry *font_tex) {
    GbiCmd *dl = Camera_AllocMainDlCmd(4U);
    s32 width = (s32)font_tex->width_minus_1 + 1;
    s32 height = (s32)font_tex->height_minus_1 + 1;
    s32 dxt_div = ((width < 0) ? ((s32)font_tex->width_minus_1 + 0x10) : width) >> 4;
    s32 dxt_num = (dxt_div <= 0) ? 0x800 : (dxt_div + 0x7FF);
    s32 texels = (((width * height) + 3) >> 2) - 1;
    s32 dxt;
    s32 tile_line;

    if (texels >= 0x800) {
        texels = 0x7FF;
    }
    dxt = (dxt_div <= 0) ? (dxt_num & 0xFFF) : ((dxt_num / dxt_div) & 0xFFF);

    dl[0].hi = 0xFD900000U;
    dl[0].lo = font_tex->img_addr;
    dl[1].hi = 0xF5900000U;
    dl[1].lo = 0x070C0300U;
    dl[2].hi = 0xE6000000U;
    dl[2].lo = 0U;
    dl[3].hi = 0xF3000000U;
    dl[3].lo = (u32)(((texels & 0xFFF) << 12) | 0x07000000 | dxt);

    dl = Camera_AllocMainDlCmd(5U);
    dl[0].hi = 0xE7000000U;
    dl[0].lo = 0U;
    tile_line = (((((s32)font_tex->width_minus_1 + 1) >> 1) + 7) >> 3) & 0x1FF;
    dl[1].hi = 0xF5800000U | (u32)(tile_line << 9);
    dl[1].lo = 0x000C0300U;
    dl[2].hi = 0xF2000000U;
    dl[2].lo = (u32)(((((s32)font_tex->width_minus_1 * 4) & 0xFFF) << 12) | (((s32)font_tex->height_minus_1 * 4) & 0xFFF));
    dl[3].hi = 0xFC30B261U;
    dl[3].lo = 0x5566FF7FU;
    dl[4].hi = 0xE3001001U;
    dl[4].lo = 0U;
}

static void Render_DrawHudGlyphQuad(s32 base_x, s32 base_y, s32 cur_x, s32 cur_y, const FontGlyphEntry *glyph, s32 *prev_x_cursor) {
    GbiCmd *dl = Camera_AllocMainDlCmd(3U);
    u32 u_fp = (u32)glyph->u << 5;
    u32 v_fp = (u32)glyph->v << 5;
    s32 draw_y;
    s32 x0_fp;
    s32 y0_fp;
    s32 x1_fp;
    s32 y1_fp;
    u32 rect_rate;

    if (gHud_DrawSplitscreenBorders_Flag != 0) {
        draw_y = base_y + ((cur_y - (s32)glyph->y_offset) * 2);
        x0_fp = ((base_x + cur_x) * 4) & 0xFFF;
        y0_fp = (draw_y * 4) & 0xFFF;
        x1_fp = ((base_x + cur_x + (s32)glyph->width) * 4) & 0xFFF;
        y1_fp = ((draw_y + ((s32)glyph->height * 2)) * 4) & 0xFFF;
        rect_rate = 0x04000200U;
    } else {
        draw_y = base_y + (cur_y - (s32)glyph->y_offset);
        x0_fp = ((base_x + cur_x) * 4) & 0xFFF;
        y0_fp = (draw_y * 4) & 0xFFF;
        x1_fp = ((base_x + cur_x + (s32)glyph->width) * 4) & 0xFFF;
        y1_fp = ((draw_y + (s32)glyph->height) * 4) & 0xFFF;
        rect_rate = 0x04000400U;
    }

    dl[0].hi = (u32)((x1_fp << 12) | y1_fp) | 0xE4000000U;
    dl[0].lo = (u32)((x0_fp << 12) | y0_fp);
    dl[1].hi = 0xE1000000U;
    dl[1].lo = (u_fp << 16) | v_fp;
    dl[2].hi = 0xF1000000U;
    dl[2].lo = rect_rate;
    (void)prev_x_cursor;
}

void Render_DrawHudTextOrBar(s32 pos_x, s32 pos_y, void *hud_elem, s32 *clip_rect) {
    HudSpriteElem *elem = hud_elem;
    const FontGlyphTable *font;
    const MaterialTextureEntry *tex_table;
    const u8 *text_bytes;
    s32 cur_x;
    s32 cur_y;
    s32 prev_char = 0;
    u32 i;

    (void)clip_rect;

    if ((u8)AnimBank_IsSlotLoaded(0x2A) == 0U) {
        return;
    }

    gRender_DrawHudTextOrBar_Flag_2 = 0U;
    gRender_DrawHudTextOrBar_State_3 = 0U;
    font = Camera_VoidPtrToFontTable(Font_GetGlyphTable((u16)Font_ResolveIdFromFlags(elem->flags)));
    cur_x = (s32)(u16)elem->pos_x;
    cur_y = (s32)(u16)elem->pos_y;
    tex_table = Camera_GetFontTextureBank()->tex_table;

    if (elem->flags & 0x201U) {
        s32 wrapped_w = Font_GetOverlayElementWrappedHeight(elem);
        if (elem->flags & 1U) {
            wrapped_w = (s32)((u32)wrapped_w >> 1);
        }
        cur_x -= wrapped_w;
    }

    Render_SetupHudFontTexture(&tex_table[font->tex_index]);
    text_bytes = Camera_U32AsBytes((u32)elem->text_ptr);

    for (i = 0U; i < elem->text_len; i++) {
        u8 ch = text_bytes[i];
        s32 draw_printable = 0;

        switch ((HudTextControlCode)ch) {
        case HUD_TEXT_CTRL_SET_X:
            i += 1U;
            cur_x = (s32)(s8)text_bytes[i] * 2;
            break;
        case HUD_TEXT_CTRL_ADVANCE_X: {
            s32 adv;
            i += 1U;
            adv = (s32)(s8)text_bytes[i];
            cur_x += adv;
            gRender_DrawHudTextOrBar_State_1 += (u32)adv;
            break;
        }
        case HUD_TEXT_CTRL_SET_WRAP_INDENT:
            gRender_DrawHudTextOrBar_State_3 = 0x12U;
            /* fall through */
        case HUD_TEXT_CTRL_SET_WRAP:
            i += 1U;
            gRender_DrawHudTextOrBar_State_1 = 0U;
            gRender_DrawHudTextOrBar_Flag_2 = (u32)text_bytes[i] * 2U;
            break;
        case HUD_TEXT_CTRL_SET_COLOR:
            i += 1U;
            if (gRender_DrawHudTextOrBar_Flag_1 == 0) {
                GbiCmd *dl = Camera_AllocMainDlCmd(1U);
                u32 rgba = Camera_GetHudTextColorTable()[(s8)text_bytes[i]];
                dl->hi = 0xFA000000U;
                dl->lo = rgba;
            }
            break;
        case HUD_TEXT_CTRL_SKIP_BYTE:
            i += 1U;
            break;
        case HUD_TEXT_CTRL_SET_COLOR_ALPHA:
            i += 1U;
            if (gRender_DrawHudTextOrBar_Flag_1 == 0) {
                GbiCmd *dl = Camera_AllocMainDlCmd(1U);
                u32 base_color = Camera_GetHudTextColorTable()[text_bytes[i] & 0xFU];
                u32 alpha = (u32)Camera_GetHudAlphaState()->alpha;
                dl->hi = 0xFA000000U;
                dl->lo = (base_color & 0xFFFFFF00U) | alpha;
            }
            break;
        case HUD_TEXT_CTRL_TAB:
            cur_x = (s32)(((u32)cur_x >> 4) + 1U) << 4;
            break;
        case HUD_TEXT_CTRL_NEWLINE:
            cur_y += 3 + (s32)font->glyph_block[0x148];
            cur_x = (s32)(u16)elem->pos_x;
            gRender_DrawHudTextOrBar_State_1 = 0U;
            if (elem->flags & 1U) {
                s32 fid = Font_ResolveIdFromFlags(elem->flags) & 0xFFFF;
                s32 rem_len = ((s32)elem->text_len - 1) - (s32)i;
                s32 line_w = Font_MeasureWrappedTextHeight((s32)(elem->text_ptr + (s32)i + 1), (u16)(rem_len & 0xFFFF), elem->flags, fid, (u16)gRender_DrawHudTextOrBar_State_2);
                cur_x -= (s32)((u32)line_w >> 1);
            }
            break;
        case HUD_TEXT_CTRL_SPACE: {
            u32 space_w = font->space_width;
            cur_x += (s32)space_w;
            gRender_DrawHudTextOrBar_State_1 += space_w;
            break;
        }
        default:
            draw_printable = 1;
            break;
        }

        if (draw_printable != 0) {
            u32 glyph_idx = (u32)ch - 0x21U;
            const FontGlyphEntry *glyph;
            s32 adv;

            if (gRender_DrawHudTextOrBar_Flag_2 != 0U) {
                s32 word_w = Font_NextCodepoint(Camera_ConstToVoidPtr(font), Camera_ConstBytesAsS8Ptr(&text_bytes[i])) & 0xFFFF;

                if (gRender_DrawHudTextOrBar_State_1 + (u32)word_w >= gRender_DrawHudTextOrBar_Flag_2) {
                    cur_y += 3 + (s32)font->glyph_block[0x148];
                    gRender_DrawHudTextOrBar_State_1 = 0U;
                    if (elem->flags & 1U) {
                        s32 fid = Font_ResolveIdFromFlags(elem->flags) & 0xFFFF;
                        s32 rem_len = (s32)elem->text_len - (s32)i;
                        s32 line_w = Font_MeasureWrappedTextHeight((s32)(elem->text_ptr + (s32)i), (u16)(rem_len & 0xFFFF), elem->flags, fid, (u16)gRender_DrawHudTextOrBar_State_2);
                        cur_x = (s32)(u16)elem->pos_x - (s32)((u32)line_w >> 1);
                    } else {
                        cur_x = (s32)(u16)elem->pos_x + (s32)gRender_DrawHudTextOrBar_State_3;
                    }
                }
            }

            if (font->kerning_table != NULL) {
                const FontKerningEntry *kern = &font->kerning_table[prev_char];
                u32 k;

                for (k = 0U; k < kern->pair_count; k++) {
                    if (kern->pairs[k * 2U] == ch) {
                        cur_x -= (s32)(s8)kern->pairs[(k * 2U) + 1U];
                        break;
                    }
                }
            }

            glyph = Camera_GetGlyphEntry(font, glyph_idx);
            Render_DrawHudGlyphQuad(pos_x, pos_y, cur_x, cur_y, glyph, &prev_char);
            prev_char = (s32)glyph_idx;
            adv = (s32)glyph->width + (s32)font->char_spacing;
            cur_x += adv;
            gRender_DrawHudTextOrBar_State_1 += (u32)adv;
        }
    }

    {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xE8000000U;
        dl->lo = 0U;
    }
}
