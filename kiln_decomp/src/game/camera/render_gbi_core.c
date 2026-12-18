/* Modular unit camera/render_gbi_core: Render_SubmitDisplayListSegment, Render_ResetTextureAnimList, Render_RegisterTextureAnim and helpers. */

#include "game_api.h"
#include "camera/camera_and_gbi.h"

static u32 Render_CheckPrebakedLoadBlock(u32 width, u32 height, u32 clamp_s, u32 clamp_t);
static void Render_EmitMaterialVertexBatchHeader(u32 vtx_count, s32 vtx_base_addr, s32 emit_flag, s32 *out_dl_used);
static void Render_EmitTextureLoad16bPair(u32 timg_hi, u32 tile7_hi, u32 tile0_hi_base, u32 img_addr, u32 width, u32 height, u32 clamp_s, u32 clamp_t);
static void Render_EmitTextureLoad4bCommon(u32 tile0_hi_base, u32 width, u32 height, u32 clamp_s, u32 clamp_t);
static void Render_EmitTextureLoadCommandsInternal(const u8 *mat_cmd, u32 tile_mode, const MaterialTextureEntry *tex_table, u8 emit_flag, s32 *out_dl_count);
static u32 Render_PackGbiTriWord(u32 opcode_hi, u32 v0, u32 v1, u32 v2);
static const u8 *Render_ProcessMaterialTriBatch(const u8 *cmd, s32 emit_flag, s32 *out_dl_used);

void Render_SubmitDisplayListSegment(s32 *mesh_entry) {
    MeshDisplayEntry *entry = Camera_AsMeshDisplayEntry(mesh_entry);

    if ((entry->dl_cmds != 0) || (ModelAsset_BuildDisplayList(entry), entry->dl_cmds != 0)) {
        GbiCmd *dl;

        if (!(entry->frame_stamp & 0x80U)) {
            entry->frame_stamp = gModelRender_SubmitDlAtS32_Buffer[0];
        }
        dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xDE000000U;
        dl->lo = (u32)entry->dl_cmds;
    }
}

void Render_ResetTextureAnimList(void) {
    gRender_TickTextureAnims_Counter = 0U;
}

void Render_RegisterTextureAnim(void *tex_header) {
    TextureAnimHeader *hdr = tex_header;
    TextureAnimState **anim_list = Camera_GetTexAnimList();
    TextureAnimState *anim;
    s32 width = (s32)hdr->width_minus_1 + 1;
    s32 height = (s32)hdr->height_minus_1 + 1;
    s16 frame_pixels;

    anim = (TextureAnimState *)(uintptr_t)Memory_AllocTagged(0x10, 0x20);
    anim_list[gRender_TickTextureAnims_Counter] = anim;
    frame_pixels = (s16)(width * height);

    anim->dl_timg_addr_slot = Camera_U32AsU32Ptr(gCamera_MatDlCmd + 4U);
    anim->current_frame = 0U;
    anim->tick_counter = 0U;
    anim->base_tex_addr = hdr->base_tex_addr;
    anim->frame_count = hdr->frame_count;
    anim->frame_delay = hdr->frame_delay;
    anim->frame_byte_stride = frame_pixels;
    if (!(hdr->flags & 1U)) {
        anim->frame_byte_stride = (s16)((u32)((s32)frame_pixels & 0xFFFF) >> 1);
    }
    gRender_TickTextureAnims_Counter += 1U;
}

void Render_TickTextureAnims(void) {
    TextureAnimState **anim_list = Camera_GetTexAnimList();
    u32 idx;

    for (idx = 0U; idx < gRender_TickTextureAnims_Counter; idx++) {
        TextureAnimState *anim = anim_list[idx];
        u8 next_tick = (u8)(anim->tick_counter + 1U);

        anim->tick_counter = next_tick;
        if ((u32)anim->frame_delay < (u32)next_tick) {
            u8 next_frame;

            anim->tick_counter = 0U;
            next_frame = (u8)(anim->current_frame + 1U);
            anim->current_frame = next_frame;
            if (next_frame == anim->frame_count) {
                anim->current_frame = 0U;
            }
            *anim->dl_timg_addr_slot = anim->base_tex_addr + (u32)((s32)anim->current_frame * (s32)anim->frame_byte_stride);
        }
    }
}

s32 Render_GetBitsPerPixelCode(u32 bpp) {
    if (bpp == 0x20U) {
        return 5;
    }
    if (bpp < 0x21U) {
        if (bpp == 0x10U) {
            return 4;
        }
        return 0;
    }
    if (bpp == 0x40U) {
        return 6;
    }
    if (bpp == 0x80U) {
        return 7;
    }
    return 0;
}

void Render_ResetGbiTextureState(void) {
    Render_ResetTextureAnimList();
    gCamera_MatDlCmd = 0U;
    gCamera_MatVertex = 0;
    gRender_ResetGbiTextureState_State = 0;
}

void Render_SetActiveTextureTable(s32 table_count, void *table_ptr) {
    gCamera_MatDlCmd = (u32)(uintptr_t)(table_ptr);
    gCamera_MatVertex = table_count;
}

void Render_WriteScaledVertex(void *out_vtx, s32 pos_array, s32 uv_array, s32 color_array, s32 pos_idx, s32 color_idx, s32 uv_idx, f32 scale) {
    GbiVertex *vtx = out_vtx;
    const Vec3f *positions = Camera_S32AsVec3fPtr(pos_array);
    const u32 *colors = Camera_S32AsU32Ptr(color_array);
    const s32 *uvs = Camera_S32AsS32Ptr(uv_array);
    const Vec3f *pos = &positions[pos_idx];

    vtx->x = (s16)(s32)(pos->x * scale * 64.0f);
    vtx->y = (s16)(s32)(pos->y * scale * 64.0f);
    vtx->z = (s16)(s32)(pos->z * scale * 64.0f);
    vtx->uv_packed = (s32)colors[color_idx];
    vtx->color_rgba = (u32)uvs[uv_idx];
}

u32 Render_ComputeLoadBlockDxtWord(u32 texels, u32 width_div, u32 dxt_num) {
    u32 dxt;

    if (texels >= 0x800U) {
        texels = 0x7FFU;
    }
    if (width_div != 0U) {
        dxt = (dxt_num / width_div) & 0xFFFU;
    } else {
        dxt = dxt_num & 0xFFFU;
    }
    return ((texels & 0xFFFU) << 12) | dxt;
}

static u32 Render_CheckPrebakedLoadBlock(u32 width, u32 height, u32 clamp_s, u32 clamp_t) {
    if ((clamp_s != 0U) || (clamp_t != 0U)) {
        return 0U;
    }
    if ((width == 0x40U) && (height == 0x40U)) {
        return 5U;
    }
    if ((width == 0x20U) && (height == 0x80U)) {
        return 4U;
    }
    if ((width == 0x80U) && (height == 0x20U)) {
        return 3U;
    }
    if ((width == 0x20U) && (height == 0x40U)) {
        return 2U;
    }
    if ((width == 0x20U) && (height == 0x20U)) {
        return 1U;
    }
    return 0U;
}

static void Render_EmitTextureLoad16bPair(u32 timg_hi, u32 tile7_hi, u32 tile0_hi_base, u32 img_addr, u32 width, u32 height, u32 clamp_s, u32 clamp_t) {
    GbiCmd *cmd;
    s32 mask_t;
    s32 mask_s;
    u32 width_div;
    u32 dxt_num;
    u32 texels;
    u32 tile_line;

    cmd = Camera_AllocMatDlCmd(2U);
    cmd[0].hi = timg_hi;
    cmd[0].lo = img_addr & ~7U;
    cmd[1].hi = tile7_hi;
    mask_t = Render_GetBitsPerPixelCode(height);
    mask_s = Render_GetBitsPerPixelCode(width);
    cmd[1].lo = (clamp_t << 18) | (((u32)mask_t & 0xFU) << 14) | 0x07000000U | (clamp_s << 8) | (((u32)mask_s & 0xFU) << 4);

    width_div = width >> 3;
    dxt_num = (width_div != 0U) ? (width_div + 0x7FFU) : 0x800U;
    texels = (((width * height) + 1U) >> 1) - 1U;
    cmd = Camera_AllocMatDlCmd(2U);
    cmd[0].hi = 0xE6000000U;
    cmd[0].lo = 0U;
    cmd[1].hi = 0xF3000000U;
    cmd[1].lo = 0x07000000U | Render_ComputeLoadBlockDxtWord(texels, width_div, dxt_num);

    cmd = Camera_AllocMatDlCmd(2U);
    cmd[0].hi = 0xE7000000U;
    cmd[0].lo = 0U;
    tile_line = ((width + 7U) >> 3) & 0x1FFU;
    cmd[1].hi = tile0_hi_base | (tile_line << 9);
    mask_t = Render_GetBitsPerPixelCode(height);
    mask_s = Render_GetBitsPerPixelCode(width);
    cmd[1].lo = (clamp_t << 18) | (((u32)mask_t & 0xFU) << 14) | (clamp_s << 8) | (((u32)mask_s & 0xFU) << 4);

    cmd = Camera_AllocMatDlCmd(1U);
    cmd->hi = 0xF2000000U;
    cmd->lo = ((((width - 1U) * 4U) & 0xFFFU) << 12) | (((height - 1U) * 4U) & 0xFFFU);
}

static void Render_EmitTextureLoad4bCommon(u32 tile0_hi_base, u32 width, u32 height, u32 clamp_s, u32 clamp_t) {
    GbiCmd *cmd;
    s32 mask_t;
    s32 mask_s;
    u32 tile_line;

    cmd = Camera_AllocMatDlCmd(2U);
    cmd[0].hi = 0xE7000000U;
    cmd[0].lo = 0U;
    tile_line = (((width >> 1) + 7U) >> 3) & 0x1FFU;
    cmd[1].hi = tile0_hi_base | (tile_line << 9);
    mask_t = Render_GetBitsPerPixelCode(height);
    mask_s = Render_GetBitsPerPixelCode(width);
    cmd[1].lo = (clamp_t << 18) | (((u32)mask_t & 0xFU) << 14) | (clamp_s << 8) | (((u32)mask_s & 0xFU) << 4);

    cmd = Camera_AllocMatDlCmd(1U);
    cmd->hi = 0xF2000000U;
    cmd->lo = ((((width - 1U) * 4U) & 0xFFFU) << 12) | (((height - 1U) * 4U) & 0xFFFU);
}

static void Render_EmitTextureLoadCommandsInternal(const u8 *mat_cmd, u32 tile_mode, const MaterialTextureEntry *tex_table, u8 emit_flag, s32 *out_dl_count) {
    u8 tex_idx = mat_cmd[1];
    const MaterialTextureEntry *entry = &tex_table[tex_idx];
    u32 clamp_s = (entry->flags & 2U) ? 3U : 0U;
    u32 clamp_t = (entry->flags & 4U) ? 3U : 0U;
    u32 width;
    u32 height;
    u32 img_addr;
    s32 is_intensity_mode = 0;

    if ((emit_flag != 0U) && (entry->anim_flag != 1U)) {
        gModel_LoadAndBuildGeometry_Flag = 1;
        Render_RegisterTextureAnim(Camera_ConstToVoidPtr(entry));
    }

    width = (u32)entry->width_minus_1 + 1U;
    height = (u32)entry->height_minus_1 + 1U;
    img_addr = entry->img_addr;

    switch ((GbiTileLoadMode)tile_mode) {
    case TILE_LOAD_NONE:
    case TILE_LOAD_SKIP_11:
        return;
    case TILE_LOAD_IA_5:
    case TILE_LOAD_IA_6:
    case TILE_LOAD_IA_9:
    case TILE_LOAD_IA_15:
        is_intensity_mode = 1;
        break;
    case TILE_LOAD_CI_1:
    case TILE_LOAD_CI_2:
    case TILE_LOAD_CI_3:
    case TILE_LOAD_CI_4:
    case TILE_LOAD_CI_7:
    case TILE_LOAD_CI_8:
    case TILE_LOAD_CI_10:
    case TILE_LOAD_CI_12:
    case TILE_LOAD_CI_13:
    case TILE_LOAD_CI_14:
    case TILE_LOAD_CI_16:
        is_intensity_mode = 0;
        break;
    default:
        return;
    }

    if (is_intensity_mode == 0) {
        if (entry->flags & 1U) {
            if (emit_flag != 0U) {
                Render_EmitTextureLoad16bPair(0xFD500000U, 0xF5500000U, 0xF5480000U, img_addr, width, height, clamp_s, clamp_t);
            } else {
                *out_dl_count += 7;
            }
            return;
        }

        {
            u32 prebaked_tile = Render_CheckPrebakedLoadBlock(width, height, clamp_s, clamp_t);

            if (emit_flag != 0U) {
                GbiCmd *cmd = Camera_AllocMatDlCmd(1U);
                u32 width_div = width >> 4;
                u32 dxt_num = (width_div != 0U) ? (width_div + 0x7FFU) : 0x800U;
                u32 texels = (((width * height) + 3U) >> 2) - 1U;

                cmd->hi = 0xFD500000U;
                cmd->lo = img_addr;
                if (prebaked_tile != 0U) {
                    cmd = Camera_AllocMatDlCmd(2U);
                    cmd[0].hi = 0xE6000000U;
                    cmd[0].lo = 0U;
                    cmd[1].hi = 0xF3000000U;
                    cmd[1].lo = (prebaked_tile << 24) | Render_ComputeLoadBlockDxtWord(texels, width_div, dxt_num);
                } else {
                    s32 mask_t;
                    s32 mask_s;

                    cmd = Camera_AllocMatDlCmd(1U);
                    cmd->hi = 0xF5500000U;
                    mask_t = Render_GetBitsPerPixelCode(height);
                    mask_s = Render_GetBitsPerPixelCode(width);
                    cmd->lo = (clamp_t << 18) | (((u32)mask_t & 0xFU) << 14) | 0x07000000U | (clamp_s << 8) | (((u32)mask_s & 0xFU) << 4);

                    cmd = Camera_AllocMatDlCmd(2U);
                    cmd[0].hi = 0xE6000000U;
                    cmd[0].lo = 0U;
                    cmd[1].hi = 0xF3000000U;
                    cmd[1].lo = 0x07000000U | Render_ComputeLoadBlockDxtWord(texels, width_div, dxt_num);
                }
                Render_EmitTextureLoad4bCommon(0xF5400000U, width, height, clamp_s, clamp_t);
            } else {
                if (prebaked_tile == 0U) {
                    *out_dl_count += 1;
                }
                *out_dl_count += 6;
            }
        }
        return;
    }

    if (entry->flags & 1U) {
        if (emit_flag != 0U) {
            Render_EmitTextureLoad16bPair(0xFD900000U, 0xF5900000U, 0xF5880000U, img_addr, width, height, clamp_s, clamp_t);
        } else {
            *out_dl_count += 7;
        }
        return;
    }

    if (emit_flag != 0U) {
        GbiCmd *cmd;
        s32 mask_t;
        s32 mask_s;
        u32 width_div;
        u32 dxt_num;
        u32 texels;

        cmd = Camera_AllocMatDlCmd(2U);
        cmd[0].hi = 0xFD900000U;
        cmd[0].lo = img_addr & ~7U;
        cmd[1].hi = 0xF5900000U;
        mask_t = Render_GetBitsPerPixelCode(height);
        mask_s = Render_GetBitsPerPixelCode(width);
        cmd[1].lo = (clamp_t << 18) | (((u32)mask_t & 0xFU) << 14) | 0x07000000U | (clamp_s << 8) | (((u32)mask_s & 0xFU) << 4);

        width_div = width >> 4;
        dxt_num = (width_div != 0U) ? (width_div + 0x7FFU) : 0x800U;
        texels = (((width * height) + 3U) >> 2) - 1U;
        cmd = Camera_AllocMatDlCmd(2U);
        cmd[0].hi = 0xE6000000U;
        cmd[0].lo = 0U;
        cmd[1].hi = 0xF3000000U;
        cmd[1].lo = 0x07000000U | Render_ComputeLoadBlockDxtWord(texels, width_div, dxt_num);

        Render_EmitTextureLoad4bCommon(0xF5800000U, width, height, clamp_s, clamp_t);
    } else {
        *out_dl_count += 7;
    }
}

void Render_EmitTextureLoadCommands(void *tex_info, void *dl_ptr, s32 tile_mode, void *tex_table, s32 flags) {
    s32 *out_dl_count = dl_ptr;
    const u8 *mat_cmd = tex_info;
    const MaterialTextureEntry *table = tex_table;

    Render_EmitTextureLoadCommandsInternal(mat_cmd, (u32)tile_mode, table, (u8)flags, out_dl_count);
}

void Render_EmitCombineAndBlendMode(void *mat_cmd, s32 *dl_ptr, u32 blend_mode, s32 unused_arg, void *tex_table, u8 flags, s32 *out_state) {
    const u8 *cmd_bytes = mat_cmd;
    const MaterialPaletteEntry *pal_table = tex_table;
    const MaterialPaletteEntry *pal = &pal_table[cmd_bytes[1]];
    s32 is_one_cycle = 0;

    (void)unused_arg;

    if ((blend_mode == 9U) || (blend_mode == 0xFU) || ((blend_mode < 7U) && (blend_mode >= 5U))) {
        is_one_cycle = 1;
    }

    if (is_one_cycle != 0) {
        if (*dl_ptr != 1) {
            if (flags != 0U) {
                GbiCmd *cmd = Camera_AllocMatDlCmd(1U);
                cmd->hi = 0xE3001001U;
                cmd->lo = 0U;
            } else {
                *out_state += 1;
            }
            *dl_ptr = 1;
        }
        return;
    }

    if (*dl_ptr != 2) {
        if (flags != 0U) {
            GbiCmd *cmd = Camera_AllocMatDlCmd(1U);
            cmd->hi = 0xE3001001U;
            cmd->lo = 0x8000U;
        } else {
            *out_state += 1;
        }
        *dl_ptr = 2;
    }

    if (pal->format_tag == 0xFFU) {
        if (flags != 0U) {
            GbiCmd *cmd = Camera_AllocMatDlCmd(4U);
            cmd[0].hi = 0xFD100000U;
            cmd[0].lo = pal->tlut_addr & ~7U;
            cmd[1].hi = 0xE6000000U;
            cmd[1].lo = 0U;
            cmd[2].hi = 0xF0000000U;
            cmd[2].lo = 0x063FC000U;
            cmd[3].hi = 0xE7000000U;
            cmd[3].lo = 0U;
        } else {
            *out_state += 4;
        }
    }

    if (pal->format_tag == 0xFU) {
        if (flags != 0U) {
            GbiCmd *cmd = Camera_AllocMatDlCmd(4U);
            cmd[0].hi = 0xFD100000U;
            cmd[0].lo = pal->tlut_addr & ~7U;
            cmd[1].hi = 0xE6000000U;
            cmd[1].lo = 0U;
            cmd[2].hi = 0xF0000000U;
            cmd[2].lo = 0x0603C000U;
            cmd[3].hi = 0xE7000000U;
            cmd[3].lo = 0U;
        } else {
            *out_state += 4;
        }
    }
}

static u32 Render_PackGbiTriWord(u32 opcode_hi, u32 v0, u32 v1, u32 v2) {
    return opcode_hi | (((v0 * 2U) & 0xFFU) << 16) | ((v1 << 9) & 0xFE00U) | ((v2 * 2U) & 0xFFU);
}

static void Render_EmitMaterialVertexBatchHeader(u32 vtx_count, s32 vtx_base_addr, s32 emit_flag, s32 *out_dl_used) {
    if (emit_flag != 0) {
        GbiCmd *cmd = Camera_AllocMatDlCmd(1U);
        cmd->hi = 0x01000000U | (vtx_count << 12) | ((vtx_count & 0x7FU) << 1);
        cmd->lo = (u32)vtx_base_addr - 0x80000000U;
    } else {
        *out_dl_used += 1;
    }
}

static const u8 *Render_ProcessMaterialTriBatch(const u8 *cmd, s32 emit_flag, s32 *out_dl_used) {
    u32 tri_count = cmd[1];
    u32 pair_count = tri_count >> 1;
    u32 pair_idx;

    cmd += 2;
    for (pair_idx = 0U; pair_idx < pair_count; pair_idx++) {
        if (emit_flag != 0) {
            GbiCmd *dl = Camera_AllocMatDlCmd(1U);
            dl->hi = Render_PackGbiTriWord(0x06000000U, cmd[0], cmd[1], cmd[2]);
            dl->lo = Render_PackGbiTriWord(0U, cmd[3], cmd[4], cmd[5]);
        } else {
            *out_dl_used += 1;
        }
        cmd += 6;
    }

    if (tri_count & 1U) {
        if (emit_flag != 0) {
            GbiCmd *dl = Camera_AllocMatDlCmd(1U);
            dl->hi = Render_PackGbiTriWord(0x05000000U, cmd[0], cmd[1], cmd[2]);
            dl->lo = 0U;
        } else {
            *out_dl_used += 1;
        }
        cmd += 3;
    }
    return cmd;
}

void Render_BuildMaterialDisplayList(u16 *cmd_stream, u16 *pos_data, u16 *uv_data, u16 *color_data, s32 mat_flags, f32 vtx_scale, s32 vtx_buf, s32 dl_buf, s32 pass_mode, s32 *out_vtx_used, s32 *out_dl_used) {
    const u8 *cmd = Camera_U16PtrAsBytes(cmd_stream);
    const MaterialTextureEntry *tex_table = Camera_S32AsTexTable(vtx_buf);
    const MaterialPaletteEntry *pal_table = Camera_S32AsPalTable(dl_buf);
    s32 pos_addr = (s32)(uintptr_t)(pos_data);
    s32 uv_addr = (s32)(uintptr_t)(uv_data);
    s32 color_addr = (s32)(uintptr_t)(color_data);
    s32 cycle_state = -1;
    u32 dl_start = gCamera_MatDlCmd;
    s32 emit_flag = (s32)(s8)pass_mode;

    gModel_LoadAndBuildGeometry_Flag = 0;

    while (cmd[0] != (u8)MAT_CMD_END) {
        switch ((MaterialCmdOpcode)cmd[0]) {
        case MAT_CMD_VTX_U8_TRIPLE: {
            u32 count = cmd[1];
            s32 vtx_base = gCamera_MatVertex;
            const u8 *p = cmd + 2;
            u32 i;

            for (i = 0U; i < count; i++, p += 3) {
                if (emit_flag != 0) {
                    Render_WriteScaledVertex(Camera_AllocMatVertex(), pos_addr, uv_addr, color_addr, p[0], p[1], p[2], vtx_scale);
                } else {
                    *out_vtx_used += 1;
                }
            }
            Render_EmitMaterialVertexBatchHeader(count, vtx_base, emit_flag, out_dl_used);
            cmd += 2U + (count * 3U);
            break;
        }
        case MAT_CMD_VTX_U16_TRIPLE: {
            u32 count = cmd[1];
            s32 vtx_base = gCamera_MatVertex;
            const u8 *p = cmd + 2;
            u32 i;

            for (i = 0U; i < count; i++, p += 6) {
                s32 pos_idx = (s32)(((u32)p[0] << 8) | p[1]);
                s32 color_idx = (s32)(((u32)p[2] << 8) | p[3]);
                s32 uv_idx = (s32)(((u32)p[4] << 8) | p[5]);

                if (emit_flag != 0) {
                    Render_WriteScaledVertex(Camera_AllocMatVertex(), pos_addr, uv_addr, color_addr, pos_idx, color_idx, uv_idx, vtx_scale);
                } else {
                    *out_vtx_used += 1;
                }
            }
            Render_EmitMaterialVertexBatchHeader(count, vtx_base, emit_flag, out_dl_used);
            cmd += 2U + (count * 6U);
            break;
        }
        case MAT_CMD_VTX_U8_SINGLE: {
            u32 count = cmd[1];
            s32 vtx_base = gCamera_MatVertex;
            const u8 *p = cmd + 2;
            u32 i;

            for (i = 0U; i < count; i++, p += 1) {
                s32 idx = p[0];

                if (emit_flag != 0) {
                    Render_WriteScaledVertex(Camera_AllocMatVertex(), pos_addr, uv_addr, color_addr, idx, idx, idx, vtx_scale);
                } else {
                    *out_vtx_used += 1;
                }
            }
            Render_EmitMaterialVertexBatchHeader(count, vtx_base, emit_flag, out_dl_used);
            cmd += 2U + count;
            break;
        }
        case MAT_CMD_VTX_U16_SINGLE: {
            u32 count = cmd[1];
            s32 vtx_base = gCamera_MatVertex;
            const u8 *p = cmd + 2;
            u32 i;

            for (i = 0U; i < count; i++, p += 2) {
                s32 idx = (s32)(((u32)p[0] << 8) | p[1]);

                if (emit_flag != 0) {
                    Render_WriteScaledVertex(Camera_AllocMatVertex(), pos_addr, uv_addr, color_addr, idx, idx, idx, vtx_scale);
                } else {
                    *out_vtx_used += 1;
                }
            }
            Render_EmitMaterialVertexBatchHeader(count, vtx_base, emit_flag, out_dl_used);
            cmd += 2U + (count * 2U);
            break;
        }
        case MAT_CMD_TRI_LIST:
            while (cmd[0] == (u8)MAT_CMD_TRI_LIST) {
                if (cmd[4] == (u8)MAT_CMD_TRI_LIST) {
                    if (emit_flag != 0) {
                        GbiCmd *dl = Camera_AllocMatDlCmd(1U);
                        dl->hi = Render_PackGbiTriWord(0x06000000U, cmd[1], cmd[2], cmd[3]);
                        dl->lo = Render_PackGbiTriWord(0U, cmd[5], cmd[6], cmd[7]);
                    } else {
                        *out_dl_used += 1;
                    }
                    cmd += 8;
                } else {
                    if (emit_flag != 0) {
                        GbiCmd *dl = Camera_AllocMatDlCmd(1U);
                        dl->hi = Render_PackGbiTriWord(0x05000000U, cmd[1], cmd[2], cmd[3]);
                        dl->lo = 0U;
                    } else {
                        *out_dl_used += 1;
                    }
                    cmd += 4;
                }
            }
            break;
        case MAT_CMD_TRI_BATCH:
            cmd = Render_ProcessMaterialTriBatch(cmd, emit_flag, out_dl_used);
            break;
        case MAT_CMD_TEX_PAL_AND_TRIS:
            Render_EmitCombineAndBlendMode(Camera_ConstToVoidPtr(cmd), &cycle_state, (u32)mat_flags, 0, Camera_ConstToVoidPtr(pal_table), (u8)emit_flag, out_dl_used);
            cmd += 1;
            Render_EmitTextureLoadCommandsInternal(cmd, (u32)mat_flags, tex_table, (u8)emit_flag, out_dl_used);
            cmd += 1;
            cmd = Render_ProcessMaterialTriBatch(cmd, emit_flag, out_dl_used);
            break;
        case MAT_CMD_PAL_TEX_AND_TRIS:
            Render_EmitTextureLoadCommandsInternal(cmd, (u32)mat_flags, tex_table, (u8)emit_flag, out_dl_used);
            Render_EmitCombineAndBlendMode(Camera_ConstToVoidPtr(cmd), &cycle_state, (u32)mat_flags, 0, Camera_ConstToVoidPtr(pal_table), (u8)emit_flag, out_dl_used);
            cmd += 1;
            cmd = Render_ProcessMaterialTriBatch(cmd, emit_flag, out_dl_used);
            break;
        case MAT_CMD_SKIP3_AND_TRIS:
            cmd += 3;
            cmd = Render_ProcessMaterialTriBatch(cmd, emit_flag, out_dl_used);
            break;
        case MAT_CMD_NOP_SKIP4:
            cmd += 4;
            break;
        case MAT_CMD_LOAD_TEXTURE:
            Render_EmitTextureLoadCommandsInternal(cmd, (u32)mat_flags, tex_table, (u8)emit_flag, out_dl_used);
            cmd += 2;
            break;
        case MAT_CMD_SET_PALETTE:
            Render_EmitCombineAndBlendMode(Camera_ConstToVoidPtr(cmd), &cycle_state, (u32)mat_flags, 0, Camera_ConstToVoidPtr(pal_table), (u8)emit_flag, out_dl_used);
            cmd += 2;
            break;
        default:
            break;
        }
    }

    if ((u8)pass_mode != 0U) {
        GbiCmd *end_dl = Camera_AllocMatDlCmd(1U);
        end_dl->hi = 0xDF000000U;
        end_dl->lo = 0U;
        osWritebackDCache(Camera_U32AsVoidPtr(dl_start), (s32)(gCamera_MatDlCmd - dl_start));
    } else {
        *out_dl_used += 1;
    }
}

void Render_UpdateActorTintAndLight(void *actor) {
    RoomNode *room = actor;
    RoomVisualHeader *vis = room->visual_hdr;

    if ((s32)vis->tint_frame_stamp != gRender_BuildAndSubmitFrame_Counter) {
        u32 mode_flags = (u32)room->flags >> 2;

        vis->tint_frame_stamp = (u16)gRender_BuildAndSubmitFrame_Counter;
        if (mode_flags & 0x10U) {
            f64 time_val = (f64)gRender_SetupViewportEntry_Counter;
            f32 pulse;
            s32 val;

            if (gRender_SetupViewportEntry_Counter < 0) {
                time_val += kConstFloat_Camera_2E98;
            }
            pulse = (Math_CosRadians((f32)time_val * 0.1f) * 64.0f) + 192.0f;
            if (pulse >= 2.1474836e9f) {
                val = (s32)(pulse - 2.1474836e9f) | (s32)0x80000000U;
            } else {
                val = (s32)pulse;
            }
            vis->env_r = (u8)val;
            vis->env_g = 0x40U;
            vis->env_b = 0x40U;
            return;
        }

        if (mode_flags & 0x80U) {
            f32 c1 = Math_CosRadians(kConstFloat_Camera_1D78 * 0.02f);
            f32 s1 = Math_SinRadians(kConstFloat_Camera_1D78 * 0.07f);
            f32 c2 = Math_CosRadians(kConstFloat_Camera_1D78 * 0.04f);
            f32 wave = c1 * (s1 * 64.0f) * c2;
            s32 val;

            if (wave >= 2.1474836e9f) {
                val = (s32)(wave - 2.1474836e9f) | (s32)0x80000000U;
            } else {
                val = (s32)wave;
            }
            val += 0x40;
            vis->env_r = (u8)val;
            vis->env_g = (u8)val;
            vis->env_b = (u8)val;
            return;
        }

        if (mode_flags & 0x40U) {
            f32 pulse = (Math_CosRadians(kConstFloat_Camera_1D78 * 0.2f) * 128.0f) + 128.0f;
            s32 val;
            u8 ch;

            if (pulse >= 2.1474836e9f) {
                val = (s32)(pulse - 2.1474836e9f) | (s32)0x80000000U;
            } else {
                val = (s32)pulse;
            }
            ch = (u8)((u32)val | 8U);
            vis->env_r = ch;
            vis->env_g = ch;
            vis->env_b = 8U;
            return;
        }

        if (mode_flags & 0x20U) {
            s32 period = (vis->env_r < 0x20U) ? 30 : 3;
            s32 roll = guRandom();

            if (roll == ((roll / period) * period)) {
                s32 rand_val = guRandom();
                s32 rounded = (rand_val < 0) ? (rand_val + 0x7F) : rand_val;
                u8 shade = (u8)((rand_val - ((rounded >> 7) << 7)) - 0x80);

                vis->env_r = shade;
                vis->env_g = shade;
                vis->env_b = shade;
            }
            return;
        }

        vis->env_r = gCamera_UpdateScreenFlash_Buffer_16[0];
        vis->env_g = gCamera_UpdateScreenFlash_Buffer_18[0];
        vis->env_b = gCamera_UpdateScreenFlash_Buffer_17[0];
    }
}

void Render_EmitActorEnvColor(void *actor, void *camera) {
    RoomNode *room = actor;
    CameraContext *cam = camera;
    RoomVisualHeader *vis = room->visual_hdr;
    GbiCmd *dl;
    u8 env_r;
    u8 env_g;
    u8 env_b;

    if (cam->flags & 2) {
        s32 luma = (((s32)vis->env_r + (s32)vis->env_g + (s32)vis->env_b) / 3) & 0xFFFF;
        env_r = (u8)((luma * (s32)gModelRender_DrawActor_Buffer_3[0]) >> 8);
        env_g = (u8)((luma * (s32)gModelRender_DrawActor_Buffer_2[0]) >> 8);
        env_b = (u8)((luma * (s32)gModelRender_DrawActor_Buffer_1[0]) >> 8);
    } else if (cam->flags & 4) {
        s32 luma = (((s32)vis->env_r + (s32)vis->env_g + (s32)vis->env_b) / 3) & 0xFFFF;
        env_r = (u8)((luma * (s32)gRender_EmitActorEnvColor_Buffer_1[0]) >> 8);
        env_g = (u8)((luma * (s32)gRender_EmitActorEnvColor_Buffer_3[0]) >> 8);
        env_b = (u8)((luma * (s32)gRender_EmitActorEnvColor_Buffer_2[0]) >> 8);
    } else {
        env_r = vis->env_r;
        env_g = vis->env_g;
        env_b = vis->env_b;
    }

    dl = Camera_AllocMainDlCmd(1U);
    dl->hi = 0xFA000000U;
    dl->lo = ((u32)env_r << 24) | ((u32)env_g << 16) | ((u32)env_b << 8) | 0x80U;
}

void Render_SetCycleType(void *unused_ctx, s32 cycle_mode) {
    (void)unused_ctx;

    if (gRender_SetCycleType_State != cycle_mode) {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        const u32 *cycle_table = Camera_GetCycleModeTable();

        gRender_SetCycleType_State = cycle_mode;
        dl->hi = 0xE3001801U;
        if (gRender_SetCycleType_Flag != 0) {
            dl->lo = 0xC0U;
        } else {
            dl->lo = cycle_table[cycle_mode];
        }
    }
}

void Render_BeginFrameMatrices(void) {
    RenderFrameContext *frame = Camera_GetFrameContext();
    N64Mtx *mtx0;
    N64Mtx *mtx1;
    N64Mtx *tmp_mtx = Camera_GetScratchN64Matrix();
    u32 next_slot;

    Render_TickTextureAnims();
    mtx0 = frame->mtx_pool;
    gRender_QueueOrDrawEntity_Buffer[0] = 0U;
    gAngle_Diff12Bit_State_2 = 0U;
    gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(mtx0);
    guMtxIdent(mtx0);

    next_slot = gAngle_Diff12Bit_State_2 + 1U;
    gAngle_Diff12Bit_State_2 = next_slot;
    mtx1 = &frame->mtx_pool[next_slot];
    gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(mtx1);
    guRotate(mtx1, -180.0f, 0.0f, 1.0f, 0.0f);
    guRotate(tmp_mtx, 180.0f, 0.0f, 0.0f, 1.0f);
    guMtxCatL(tmp_mtx, mtx1, mtx1);
}

s32 Render_BuildViewBillboardMatrix(s32 mtx_slot) {
    const s32 *mask_table = Camera_GetBillboardMaskTable();
    s32 local_masks[6];
    s32 i;

    for (i = 0; i < 6; i++) {
        local_masks[i] = mask_table[i];
    }
    return local_masks[mtx_slot];
}

void Render_DrawPortalEntities(void *camera) {
    CameraContext *cam = camera;
    RoomNode *room = Camera_GetVisibleRoomHead();
    s32 need_pass_setup = 1;

    while (room != NULL) {
        RoomPortalLink *portal = room->visual_hdr->portal_links;
        s32 need_room_env = 1;

        while (portal != NULL) {
            if (portal->flags & 0x800U) {
                PortalMeshRef *mesh_ref = portal->portal_mesh;

                if (need_room_env != 0) {
                    if (need_pass_setup != 0) {
                        if (gRender_DrawFrameScene_Flag_3 != 0) {
                            gRender_DrawFrameScene_Flag_3 = 0;
                            Camera_BindWorldProjection();
                        }
                        if (gRender_DrawFrameScene_Flag_2 != 8) {
                            GbiCmd *dl = Camera_AllocMainDlCmd(1U);
                            gRender_DrawFrameScene_Flag_2 = 8;
                            dl->hi = 0xDE000000U;
                            dl->lo = (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_4);
                        }
                        if (gRender_DrawFrameScene_State_2 != 4) {
                            gRender_DrawFrameScene_State_2 = 4;
                            switch ((CameraVisorMode)(cam->flags & 7)) {
                            case CAM_VISOR_THERMAL: {
                                GbiCmd *dl = Camera_AllocMainDlCmd(1U);
                                dl->hi = 0xFC121824U;
                                dl->lo = 0xFF33FFFFU;
                                break;
                            }
                            case CAM_VISOR_NIGHT:
                            case CAM_VISOR_SCOPE: {
                                GbiCmd *dl = Camera_AllocMainDlCmd(1U);
                                dl->hi = 0xFC119823U;
                                dl->lo = 0xFF32FF7FU;
                                break;
                            }
                            default:
                                break;
                            }
                        }
                        {
                            GbiCmd *dl = Camera_AllocMainDlCmd(1U);
                            dl->hi = 0xDA380003U;
                            dl->lo = Camera_K0ToPhys(Camera_GetFrameContext()->mtx_pool);
                        }
                        need_pass_setup = 0;
                    }
                    Render_EmitActorEnvColor(room, cam);
                    need_room_env = 0;
                }
                Render_SubmitDisplayListSegment(mesh_ref->mesh_entry);
            }
            portal = portal->next;
        }
        room = room->next;
    }
}
