/* Modular unit render/model_geometry_core: Model_ComputeWorldAabb, Model_ComputeOrientedAabb, Model_TransformBoxByMatrix and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Model_ComputeWorldAabb(void * model_data, f32 * out_bounds, void * transform, s32 flags) {
    RenderModelMeshDef *mesh = Render_PtrAsMeshDef(model_data);
    f32 *box_out = Render_PtrAsF32(transform);
    (void)flags;

    if ((mesh != NULL) && (out_bounds != NULL)) {
        Vec3f *verts = mesh->vtx_positions;
        u16 count = mesh->vertex_count;
        f32 min_x = verts[0].x;
        f32 min_y = verts[0].y;
        f32 min_z = verts[0].z;
        f32 max_x = min_x;
        f32 max_y = min_y;
        f32 max_z = min_z;
        f32 dx;
        f32 dy;
        f32 dz;
        u16 i;

        for (i = 0; i < count; i++) {
            f32 vx = verts[i].x;
            f32 vy = verts[i].y;
            f32 vz = verts[i].z;
            if (vx < min_x) {
                min_x = vx;
            } else if (max_x < vx) {
                max_x = vx;
            }
            if (vy < min_y) {
                min_y = vy;
            } else if (max_y < vy) {
                max_y = vy;
            }
            if (vz < min_z) {
                min_z = vz;
            } else if (max_z < vz) {
                max_z = vz;
            }
        }

        dx = max_x - min_x;
        dy = max_y - min_y;
        dz = max_z - min_z;
        box_out[0] = min_x;
        box_out[1] = max_x;
        box_out[2] = min_y;
        box_out[3] = max_y;
        box_out[4] = min_z;
        box_out[5] = max_z;
        out_bounds[3] = Math_SqrtfSafe((dx * dx) + (dy * dy) + (dz * dz)) * 0.5f;
        out_bounds[0] = min_x + (dx * 0.5f);
        out_bounds[1] = min_y + (dy * 0.5f);
        out_bounds[2] = min_z + (dz * 0.5f);
    }
}

void Model_ComputeOrientedAabb(void * model_data, f32 * out_bounds, void * transform, s32 flags) {
    RenderModelMeshDef *mesh = Render_PtrAsMeshDef(model_data);
    f32 *box_out = Render_PtrAsF32(transform);
    (void)flags;

    if ((mesh != NULL) && (out_bounds != NULL)) {
        Vec3f *verts = mesh->vtx_positions;
        u16 count = mesh->vertex_count;
        f32 max_x = verts[0].x;
        f32 max_y = verts[0].y;
        f32 max_z = verts[0].z;
        f32 min_x = max_x;
        f32 min_y = max_y;
        f32 min_z = max_z;
        f32 ext_x;
        f32 ext_y;
        f32 ext_z;
        u16 i;

        for (i = 0; i < count; i++) {
            f32 vx = verts[i].x;
            f32 vy = verts[i].y;
            f32 vz = verts[i].z;
            if (vx < min_x) {
                min_x = vx;
            } else if (max_x < vx) {
                max_x = vx;
            }
            if (vy < min_y) {
                min_y = vy;
            } else if (max_y < vy) {
                max_y = vy;
            }
            if (vz < min_z) {
                min_z = vz;
            } else if (max_z < vz) {
                max_z = vz;
            }
        }

        box_out[0] = min_x;
        box_out[1] = max_x;
        box_out[2] = min_y;
        box_out[3] = max_y;
        box_out[4] = min_z;
        box_out[5] = max_z;

        ext_x = Math_Fabsf(min_x);
        if (ext_x < Math_Fabsf(max_x)) {
            ext_x = max_x;
        }
        ext_y = Math_Fabsf(min_y);
        if (ext_y < Math_Fabsf(max_y)) {
            ext_y = max_y;
        }
        ext_z = Math_Fabsf(min_z);
        if (ext_z < Math_Fabsf(max_z)) {
            ext_z = max_z;
        }
        out_bounds[3] = Math_SqrtfSafe((ext_x * ext_x) + (ext_y * ext_y) + (ext_z * ext_z));
        out_bounds[0] = 0.0f;
        out_bounds[1] = 0.0f;
        out_bounds[2] = 0.0f;
    }
}

void Model_TransformBoxByMatrix(s32 unused_arg, f32 * in_bounds, void * out_bounds, void * matrix) {
    Vec3f *verts = Render_PtrAsVec3f(in_bounds);
    f32 *sphere_out = Render_PtrAsF32(out_bounds);
    f32 *box_out = Render_PtrAsF32(matrix);

    if (sphere_out != NULL) {
        f32 max_x = verts[0].x;
        f32 max_y = verts[0].y;
        f32 max_z = verts[0].z;
        f32 min_x = max_x;
        f32 min_y = max_y;
        f32 min_z = max_z;
        f32 ext_x;
        f32 ext_y;
        f32 ext_z;
        s32 i;

        for (i = 0; i < unused_arg; i++) {
            f32 vx = verts[i].x;
            f32 vy = verts[i].y;
            f32 vz = verts[i].z;
            if (vx < min_x) {
                min_x = vx;
            } else if (max_x < vx) {
                max_x = vx;
            }
            if (vy < min_y) {
                min_y = vy;
            } else if (max_y < vy) {
                max_y = vy;
            }
            if (vz < min_z) {
                min_z = vz;
            } else if (max_z < vz) {
                max_z = vz;
            }
        }

        box_out[0] = min_x;
        box_out[1] = max_x;
        box_out[2] = min_y;
        box_out[3] = max_y;
        box_out[4] = min_z;
        box_out[5] = max_z;

        ext_x = Math_Fabsf(min_x);
        if (ext_x < Math_Fabsf(max_x)) {
            ext_x = max_x;
        }
        ext_y = Math_Fabsf(min_y);
        if (ext_y < Math_Fabsf(max_y)) {
            ext_y = max_y;
        }
        ext_z = Math_Fabsf(min_z);
        if (ext_z < Math_Fabsf(max_z)) {
            ext_z = max_z;
        }
        sphere_out[3] = Math_SqrtfSafe((ext_x * ext_x) + (ext_y * ext_y) + (ext_z * ext_z));
        sphere_out[0] = 0.0f;
        sphere_out[1] = 0.0f;
        sphere_out[2] = 0.0f;
    }
}

s32 Model_TestTriangleFrustumPlane(void * vtx_a, void * vtx_b, void * vtx_c, f32 unused_min, f32 max_z, f32 unused_x, f32 unused_y) {
    Vec3f *va = Render_PtrAsVec3f(vtx_a);
    Vec3f *vb = Render_PtrAsVec3f(vtx_b);
    Vec3f *vc = Render_PtrAsVec3f(vtx_c);

    if ((va->z < max_z) && (vb->z < max_z) && (vc->z < max_z)) {
        return 0;
    }
    if ((unused_y < va->z) && (unused_y < vb->z) && (unused_y < vc->z)) {
        return 0;
    }
    if ((va->x < unused_min) && (vb->x < unused_min) && (vc->x < unused_min)) {
        return 0;
    }
    if ((unused_x < va->x) && (unused_x < vb->x) && (unused_x < vc->x)) {
        return 0;
    }
    return 1;
}

void Model_UpdateMotionMask(void * visual) {
    RenderVisualComponent *comp = Render_PtrAsVisual(visual);

    if (((f64)comp->pos.x != 0.0) || ((f64)comp->pos.y != 0.0) || ((f64)comp->pos.z != 0.0)) {
        Render_OrMotionShift23(comp, 1U);
    }
    if (((f64)comp->rot.x != 0.0) || ((f64)comp->rot.y != 0.0) || ((f64)comp->rot.z != 0.0)) {
        Render_OrMotionShift23(comp, 2U);
    }
    if (((f64)comp->rot.x != 0.0) || ((f64)comp->rot.z != 0.0)) {
        Render_OrMotionShift23(comp, 0x80U);
    }
}

s32 Model_GetDisplayFlags(void * mesh_def) {
    RenderStageObjectPlacement *desc = (RenderStageObjectPlacement *)mesh_def;
    u32 src_flags = desc->flags_3c;
    u32 out_flags = ((src_flags & 1U) == 0U ? 0x600U : 0U) | 0x200U;

    if ((src_flags & 0x40000U) != 0U) {
        out_flags &= 0x400U;
    }
    if ((src_flags & 0x100000U) != 0U) {
        out_flags |= 0x20000000U;
    }
    if ((src_flags & 2U) != 0U) {
        out_flags |= 0x800U;
    }
    if ((src_flags & 0x80U) != 0U) {
        out_flags |= 2U;
    }
    if ((src_flags & 0x10U) != 0U) {
        out_flags |= 4U;
    }
    if ((src_flags & 0x20U) != 0U) {
        out_flags |= 8U;
    }
    if ((src_flags & 0x100U) != 0U) {
        out_flags |= 1U;
    }
    if ((src_flags & 0x40U) != 0U) {
        out_flags |= 0x10U;
    }
    if ((src_flags & 8U) != 0U) {
        out_flags |= 0x20U;
    }
    if ((src_flags & 0x400U) != 0U) {
        out_flags |= 0x80U;
    }
    if ((src_flags & 0x200U) != 0U) {
        out_flags |= 0x40U;
    }
    if ((src_flags & 0x4000U) != 0U) {
        out_flags |= 0x100000U;
    }
    if ((src_flags & 0x8000U) != 0U) {
        out_flags |= 0x200000U;
    }
    if ((src_flags & 0x80000U) != 0U) {
        out_flags |= 0x800000U;
    }
    return (s32)out_flags;
}

void Model_CountBoneCommands(u8 * cmd_stream, s32 * out_vtx_count, s32 * out_tri_count, s32 * out_extra_count) {
    u8 *cursor = cmd_stream;

    *out_vtx_count = 0;
    *out_tri_count = 0;

    while (*cursor != BONE_CMD_END) {
        u8 count;
        switch ((ModelBoneCmdOp)*cursor) {
        case BONE_CMD_VERTICES_3:
            *out_vtx_count += (s32)cursor[1];
            *out_extra_count = 0;
            cursor += ((s32)cursor[2] * 3) + 3;
            break;
        case BONE_CMD_VERTICES_2A:
            *out_vtx_count += (s32)cursor[1];
            *out_extra_count = 1;
            cursor += ((s32)cursor[2] * 6) + 3;
            break;
        case BONE_CMD_VERTICES_2B:
            *out_vtx_count += (s32)cursor[1];
            *out_extra_count = 3;
            cursor += (s32)cursor[2] + 3;
            break;
        case BONE_CMD_VERTICES_3_SKIN:
            *out_vtx_count += (s32)cursor[1];
            *out_extra_count = 2;
            cursor += ((s32)cursor[2] * 2) + 3;
            break;
        case BONE_CMD_TRI_SINGLE:
            *out_tri_count += 1;
            cursor += 4;
            break;
        case BONE_CMD_TRI_STRIP_0:
            count = cursor[1];
            cursor += 2;
            cursor += (s32)count * 3;
            *out_tri_count += (s32)count;
            break;
        case BONE_CMD_TRI_STRIP_2:
            cursor += 2;
            count = cursor[1];
            cursor += 2;
            cursor += (s32)count * 3;
            *out_tri_count += (s32)count;
            break;
        case BONE_CMD_TRI_STRIP_1:
            cursor += 1;
            count = cursor[1];
            cursor += 2;
            cursor += (s32)count * 3;
            *out_tri_count += (s32)count;
            break;
        case BONE_CMD_TRI_STRIP_3:
            cursor += 3;
            count = cursor[1];
            cursor += 2;
            cursor += (s32)count * 3;
            *out_tri_count += (s32)count;
            break;
        case BONE_CMD_TRANSFORM_4:
            cursor += 4;
            break;
        case BONE_CMD_SUBMESH_FLAG:
        case BONE_CMD_SKIP_2:
            cursor += 2;
            break;
        default:
            cursor += 4;
            break;
        }
    }
}

void Model_BuildBoneHierarchy(void * model_data, u8 * cmd_stream, void * bone_table) {
    RenderModelMeshDef *mesh = Render_PtrAsMeshDef(model_data);
    u8 *cursor = cmd_stream;
    u16 *bone_out = Render_PtrAsU16(bone_table);
    u8 *index_lut = NULL;
    u32 mode = 3;
    u8 *tri_out_8 = NULL;
    u16 *tri_out_16 = NULL;

    if ((mesh->flags_48 & 4U) != 0U) {
        tri_out_16 = Render_PtrAsU16(mesh->tri_indices);
    } else {
        tri_out_8 = Render_PtrAsU8(mesh->tri_indices);
    }

    while (*cursor != BONE_CMD_END) {
        u8 op = *cursor;
        u8 tri_count;
        u32 strip_emit = 0;

        switch ((ModelBoneCmdOp)op) {
        case BONE_CMD_VERTICES_3:
            index_lut = cursor + 2;
            mode = 0;
            cursor += ((s32)cursor[1] * 3) + 2;
            break;
        case BONE_CMD_VERTICES_2A:
            index_lut = cursor + 2;
            mode = 1;
            cursor += ((s32)cursor[1] * 6) + 2;
            break;
        case BONE_CMD_VERTICES_2B:
            index_lut = cursor + 2;
            mode = 3;
            cursor += (s32)cursor[1] + 2;
            break;
        case BONE_CMD_VERTICES_3_SKIN:
            index_lut = cursor + 2;
            mode = 2;
            cursor += ((s32)cursor[1] * 2) + 2;
            break;
        case BONE_CMD_TRI_SINGLE: {
            u16 v0 = 0;
            u16 v1 = 0;
            u16 v2 = 0;
            RenderPlane4f normal_plane;
            Vec3f *verts = mesh->vtx_positions;

            if (mode == 0U) {
                v0 = index_lut[(s32)cursor[1] * 3];
                v1 = index_lut[(s32)cursor[2] * 3];
                v2 = index_lut[(s32)cursor[3] * 3];
                tri_out_8[0] = (u8)v0;
                tri_out_8[1] = (u8)v1;
                tri_out_8[2] = (u8)v2;
                tri_out_8 += 3;
            } else if (mode == 1U) {
                u8 *p0 = &index_lut[(s32)cursor[1] * 6];
                u8 *p1 = &index_lut[(s32)cursor[2] * 6];
                u8 *p2 = &index_lut[(s32)cursor[3] * 6];
                v0 = (u16)(((u16)p0[0] << 8) | (u16)p0[1]);
                v1 = (u16)(((u16)p1[0] << 8) | (u16)p1[1]);
                v2 = (u16)(((u16)p2[0] << 8) | (u16)p2[1]);
                tri_out_16[0] = v0;
                tri_out_16[1] = v1;
                tri_out_16[2] = v2;
                tri_out_16 += 3;
            } else if (mode == 2U) {
                u8 *p0 = &index_lut[(s32)cursor[1] * 2];
                u8 *p1 = &index_lut[(s32)cursor[2] * 2];
                u8 *p2 = &index_lut[(s32)cursor[3] * 2];
                v0 = (u16)(((u16)p0[0] << 8) | (u16)p0[1]);
                v1 = (u16)(((u16)p1[0] << 8) | (u16)p1[1]);
                v2 = (u16)(((u16)p2[0] << 8) | (u16)p2[1]);
                tri_out_16[0] = v0;
                tri_out_16[1] = v1;
                tri_out_16[2] = v2;
                tri_out_16 += 3;
            } else {
                v0 = index_lut[cursor[1]];
                v1 = index_lut[cursor[2]];
                v2 = index_lut[cursor[3]];
                tri_out_8[0] = (u8)v0;
                tri_out_8[1] = (u8)v1;
                tri_out_8[2] = (u8)v2;
                tri_out_8 += 3;
            }
            Vec3_ComputeTriangleNormal(&normal_plane, &verts[v0], &verts[v1], &verts[v2]);
            *bone_out++ = 0;
            cursor += 4;
            break;
        }
        case BONE_CMD_TRI_STRIP_0:
            strip_emit = 1;
            break;
        case BONE_CMD_TRI_STRIP_2:
            mesh->submesh_flag = cursor[1];
            cursor += 2;
            strip_emit = 1;
            break;
        case BONE_CMD_TRI_STRIP_1:
            mesh->submesh_flag = cursor[1];
            cursor += 1;
            strip_emit = 1;
            break;
        case BONE_CMD_TRI_STRIP_3:
            cursor += 3;
            strip_emit = 1;
            break;
        case BONE_CMD_TRANSFORM_4:
            cursor += 4;
            break;
        case BONE_CMD_SUBMESH_FLAG:
            mesh->submesh_flag = cursor[1];
            cursor += 2;
            break;
        case BONE_CMD_SKIP_2:
            cursor += 2;
            break;
        default:
            cursor += 4;
            break;
        }

        if (strip_emit != 0U) {
            u32 t;
            tri_count = cursor[1];
            cursor += 2;
            for (t = 0; t < tri_count; t++) {
                u16 v0 = 0;
                u16 v1 = 0;
                u16 v2 = 0;
                RenderPlane4f normal_plane;
                Vec3f *verts = mesh->vtx_positions;

                if (mode == 0U) {
                    v0 = index_lut[(s32)cursor[0] * 3];
                    v1 = index_lut[(s32)cursor[1] * 3];
                    v2 = index_lut[(s32)cursor[2] * 3];
                    tri_out_8[0] = (u8)v0;
                    tri_out_8[1] = (u8)v1;
                    tri_out_8[2] = (u8)v2;
                    tri_out_8 += 3;
                } else if (mode == 1U) {
                    u8 *p0 = &index_lut[(s32)cursor[0] * 6];
                    u8 *p1 = &index_lut[(s32)cursor[1] * 6];
                    u8 *p2 = &index_lut[(s32)cursor[2] * 6];
                    v0 = (u16)(((u16)p0[0] << 8) | (u16)p0[1]);
                    v1 = (u16)(((u16)p1[0] << 8) | (u16)p1[1]);
                    v2 = (u16)(((u16)p2[0] << 8) | (u16)p2[1]);
                    tri_out_16[0] = v0;
                    tri_out_16[1] = v1;
                    tri_out_16[2] = v2;
                    tri_out_16 += 3;
                } else if (mode == 2U) {
                    u8 *p0 = &index_lut[(s32)cursor[0] * 2];
                    u8 *p1 = &index_lut[(s32)cursor[1] * 2];
                    u8 *p2 = &index_lut[(s32)cursor[2] * 2];
                    v0 = (u16)(((u16)p0[0] << 8) | (u16)p0[1]);
                    v1 = (u16)(((u16)p1[0] << 8) | (u16)p1[1]);
                    v2 = (u16)(((u16)p2[0] << 8) | (u16)p2[1]);
                    tri_out_16[0] = v0;
                    tri_out_16[1] = v1;
                    tri_out_16[2] = v2;
                    tri_out_16 += 3;
                } else {
                    v0 = index_lut[cursor[0]];
                    v1 = index_lut[cursor[1]];
                    v2 = index_lut[cursor[2]];
                    tri_out_8[0] = (u8)v0;
                    tri_out_8[1] = (u8)v1;
                    tri_out_8[2] = (u8)v2;
                    tri_out_8 += 3;
                }
                Vec3_ComputeTriangleNormal(&normal_plane, &verts[v0], &verts[v1], &verts[v2]);
                *bone_out++ = 0;
                cursor += 3;
            }
        }
    }
}

void Model_ResetTintColor(void * actor) {
    RenderVisualExt *ext = Render_PtrAsVisual(actor)->ext;
    ext->tint_b_byte = 0xFF;
    ext->tint_g_byte = 0xFF;
    ext->tint_r_byte = 0xFF;
}

void Model_UpdateKeyframePlayback(void * model_instance, void * visual, s32 * out_flag_a, s32 * out_flag_b) {
    RenderStageObjectPlacement *desc = Render_PtrAsStageObj(model_instance);
    RenderVisualComponent *comp = Render_PtrAsVisual(visual);
    RenderRomModelHeader *rom_hdr = desc->model_hdr.rom_hdr;
    u8 entity_type = rom_hdr->entity_type;
    s32 is_mp = (gAnim_InitActorRig_Buffer[0] != 0) ? 1 : 0;
    s32 ext_room_mode = 0;

    if ((desc->flags_3c & 0x400000U) != 0U) {
        comp->display_flags |= 0x100U;
    }

    switch ((ModelEntityType)entity_type) {
    case MODEL_ENTITY_ANIM_STATIC_15:
        Render_SetVisualSubFlags(comp, 2U);
        /* fall through */
    case MODEL_ENTITY_ANIM_STATIC_14:
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        Render_SetVisualSubFlags(comp, 1U);
        Render_OrMotionShift23(comp, 0x10U);
        comp->display_flags &= ~0x600U;
        comp->aux_54.bytes.param_54 = (u8)desc->param_2c;
        comp->aux_54.bytes.param_55 = (u8)desc->param_2e;
        *out_flag_a = 5;
        break;

    case MODEL_ENTITY_STATIC_PROP_18:
        comp->display_flags |= 0x1000000U;
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        break;

    case MODEL_ENTITY_STATIC_PROP_19:
        Render_OrMotionShift17(comp, 4U);
        Render_SetVisualSubFlags(comp, 8U);
        if (is_mp == 0) {
            comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        }
        break;

    case MODEL_ENTITY_STATIC_PROP_1B:
        Render_SetVisualSubFlags(comp, 8U);
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        break;

    case MODEL_ENTITY_INTERACT_1E:
    case MODEL_ENTITY_INTERACT_1F:
    case MODEL_ENTITY_INTERACT_84:
    case MODEL_ENTITY_INTERACT_85:
    case MODEL_ENTITY_INTERACT_88:
    case MODEL_ENTITY_INTERACT_89:
        *out_flag_b = 0;
        if (entity_type == MODEL_ENTITY_INTERACT_1E) {
            Render_SetVisualSubFlags(comp, 0x2000U);
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_1E;
        } else if (entity_type == MODEL_ENTITY_INTERACT_84) {
            Render_SetVisualSubFlags(comp, 0x2000U);
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_84;
        } else if (entity_type == MODEL_ENTITY_INTERACT_88) {
            Render_SetVisualSubFlags(comp, 0x2000U);
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_88;
        } else if (entity_type == MODEL_ENTITY_INTERACT_85) {
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_84;
        } else if (entity_type == MODEL_ENTITY_INTERACT_89) {
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_88;
        } else {
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_1E;
        }
        gModel_LoadAndBuildGeometry_Value_1 = comp->pos.x;
        gModel_LoadAndBuildGeometry_Value_2 = comp->pos.y;
        gModel_LoadAndBuildGeometry_Value_3 = comp->pos.z;
        comp->pos.x = 0.0f;
        comp->pos.y = 0.0f;
        comp->pos.z = 0.0f;
        comp->aux_54.bytes.param_54 = (u8)desc->param_2c;
        comp->aux_54.bytes.param_55 = (u8)desc->param_2e;
        break;

    case MODEL_ENTITY_COND_PROP_21:
        if (is_mp == 0) {
            comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        }
        break;

    case MODEL_ENTITY_DYNAMIC_OBJ_22:
        comp->ext->floor_plane_y = 65536.0f;
        ext_room_mode = 2;
        break;

    case MODEL_ENTITY_DOOR_27:
    case MODEL_ENTITY_DOOR_86:
    case MODEL_ENTITY_DOOR_8A:
        Render_SetVisualSubFlags(comp, 0x1000U);
        /* fall through */
    case MODEL_ENTITY_PROP_53:
    case MODEL_ENTITY_PROP_87:
    case MODEL_ENTITY_PROP_8B:
        if ((entity_type >= MODEL_ENTITY_DOOR_86) && (entity_type < MODEL_ENTITY_INTERACT_88)) {
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_84;
        } else if ((entity_type >= MODEL_ENTITY_DOOR_8A) && (entity_type < MODEL_ENTITY_PROP_8C)) {
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_88;
        } else {
            comp->hdr.parts.node_type = MODEL_ENTITY_INTERACT_1E;
        }
        Render_SetVisualSubFlags(comp, 0x800U);
        *out_flag_a = 1;
        gModel_LoadAndBuildGeometry_Value_1 = comp->pos.x;
        gModel_LoadAndBuildGeometry_Value_2 = comp->pos.y;
        gModel_LoadAndBuildGeometry_Value_3 = comp->pos.z;
        comp->pos.x = 0.0f;
        comp->pos.y = 0.0f;
        comp->pos.z = 0.0f;
        comp->mesh_def->model_flag = (u8)desc->param_2c;
        break;

    case MODEL_ENTITY_PROP_3C:
        Render_OrMotionShift17(comp, 1U);
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        break;

    case MODEL_ENTITY_PROP_3D:
        Render_OrMotionShift17(comp, 2U);
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        break;

    case MODEL_ENTITY_PROP_3E:
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        comp->display_flags &= ~0x400U;
        break;

    case MODEL_ENTITY_PROP_40:
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        Render_SetVisualSubFlags(comp, 4U);
        Render_OrMotionShift23(comp, 0x20U);
        comp->display_flags &= ~0x400U;
        *out_flag_a = 1;
        break;

    case MODEL_ENTITY_EXT_OBJ_43:
        Render_SetVisualSubFlags(comp, 0x40U);
        ext_room_mode = 1;
        break;
    case MODEL_ENTITY_EXT_OBJ_44:
        Render_SetVisualSubFlags(comp, 0x10U);
        ext_room_mode = 1;
        break;
    case MODEL_ENTITY_EXT_OBJ_45:
        Model_ResetTintColor(comp);
        Render_SetVisualSubFlags(comp, 0x20U);
        comp->ext->tint_b_byte = 0x80;
        comp->ext->tint_g_byte = 0x80;
        comp->ext->tint_r_byte = 0x80;
        ext_room_mode = 1;
        break;
    case MODEL_ENTITY_EXT_OBJ_42:
        ext_room_mode = 1;
        break;

    case MODEL_ENTITY_EXT_OBJ_47:
        Render_SetVisualSubFlags(comp, 0x40U);
        ext_room_mode = 2;
        break;
    case MODEL_ENTITY_EXT_OBJ_48:
        Render_SetVisualSubFlags(comp, 0x10U);
        ext_room_mode = 2;
        break;
    case MODEL_ENTITY_EXT_OBJ_49:
        Model_ResetTintColor(comp);
        Render_SetVisualSubFlags(comp, 0x20U);
        comp->ext->tint_b_byte = 0x80;
        comp->ext->tint_g_byte = 0x80;
        comp->ext->tint_r_byte = 0x80;
        ext_room_mode = 2;
        break;
    case MODEL_ENTITY_EXT_OBJ_46:
        ext_room_mode = 2;
        break;

    case MODEL_ENTITY_LIGHT_MARKER_4D:
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        break;

    case MODEL_ENTITY_EXT_OBJ_4F:
        Render_SetVisualSubFlags(comp, 0x200U);
        ext_room_mode = 2;
        break;

    case MODEL_ENTITY_EXT_OBJ_50:
        Render_SetVisualSubFlags(comp, 0x200U);
        ext_room_mode = 1;
        break;

    case MODEL_ENTITY_PROP_52:
    case MODEL_ENTITY_PROP_CB:
        Render_SetVisualSubFlags(comp, 0x400U);
        comp->display_flags &= ~0x200U;
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        break;

    case MODEL_ENTITY_PROP_68:
        Render_OrMotionShift17(comp, 4U);
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        break;

    case MODEL_ENTITY_PROP_8C:
        Render_OrMotionShift17(comp, 8U);
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        break;

    case MODEL_ENTITY_PROP_99:
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        Render_OrMotionShift17(comp, 4U);
        comp->display_flags |= 0x02000000U;
        break;
    case MODEL_ENTITY_PROP_9A:
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        Render_OrMotionShift17(comp, 4U);
        comp->display_flags |= 0x04000000U;
        break;
    case MODEL_ENTITY_PROP_9B:
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        Render_OrMotionShift17(comp, 4U);
        comp->display_flags |= 0x08000000U;
        break;
    case MODEL_ENTITY_PROP_9C:
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        Render_OrMotionShift17(comp, 4U);
        comp->display_flags |= 0x10000000U;
        break;

    case MODEL_ENTITY_PROP_9D:
        if (is_mp == 0) {
            comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        }
        break;

    case MODEL_ENTITY_PROP_9E:
        Render_SetVisualSubFlags(comp, 8U);
        if (is_mp == 0) {
            comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        }
        break;

    case MODEL_ENTITY_PROP_C8:
        Render_OrMotionShift23(comp, 0x10U);
        Render_OrMotionShift23(comp, 0x40U);
        comp->hdr.parts.node_type = MODEL_ENTITY_STATIC_PROP_18;
        comp->display_flags &= ~0x400U;
        *out_flag_b = 0;
        *out_flag_a = 0xB;
        break;

    default:
        comp->hdr.parts.node_type = entity_type;
        break;
    }

    if (ext_room_mode != 0) {
        Render_OrMotionShift17(comp, 4U);
        comp->hdr.parts.node_type = MODEL_ENTITY_EXT_OBJ_46;
        if (ext_room_mode == 2) {
            Render_OrMotionShift23(comp, 4U);
        }
        gModel_LoadAndBuildGeometry_Value_1 = comp->pos.x;
        gModel_LoadAndBuildGeometry_Value_2 = comp->pos.y;
        gModel_LoadAndBuildGeometry_Value_3 = comp->pos.z;
        comp->pos.x = 0.0f;
        comp->pos.y = 0.0f;
        comp->pos.z = 0.0f;
        if (desc->param_38 == 1U) {
            Render_OrMotionShift23(comp, 8U);
        }
    }
}

void Model_InterpolateMeshVertices(void * morph_state) {
    RenderModelMeshDef *mesh = Render_PtrAsMeshDef(morph_state);
    f32 step_x = (mesh->bounds_min[1] - mesh->bounds_min[0]) * 0.125f;
    f32 step_z = (mesh->bounds_max[2] - mesh->bounds_max[1]) * 0.125f;
    s32 tri_i;

    for (tri_i = 0; tri_i < (s32)mesh->tri_count; tri_i++) {
        u16 i0;
        u16 i1;
        u16 i2;
        Vec3f *v0;
        Vec3f *v1;
        Vec3f *v2;
        s32 cell_x;

        if ((mesh->flags_48 & 4U) != 0U) {
            u16 *tris16 = Render_PtrAsU16(mesh->tri_indices);
            i0 = tris16[tri_i * 3];
            i1 = tris16[(tri_i * 3) + 1];
            i2 = tris16[(tri_i * 3) + 2];
        } else {
            u8 *tris8 = Render_PtrAsU8(mesh->tri_indices);
            i0 = tris8[tri_i * 3];
            i1 = tris8[(tri_i * 3) + 1];
            i2 = tris8[(tri_i * 3) + 2];
        }

        v0 = &mesh->vtx_positions[i0];
        v1 = &mesh->vtx_positions[i1];
        v2 = &mesh->vtx_positions[i2];

        for (cell_x = 0; cell_x < 8; cell_x++) {
            s32 cell_z;
            for (cell_z = 0; cell_z < 8; cell_z++) {
                f32 min_x = mesh->bounds_min[0] + (step_x * (f32)cell_x);
                f32 min_z = mesh->bounds_max[1] + (step_z * (f32)cell_z);
                f32 max_x = mesh->bounds_min[0] + (step_x * (f32)(cell_x + 1));
                f32 max_z = mesh->bounds_max[1] + (step_z * (f32)(cell_z + 1));

                if ((Model_TestTriangleFrustumPlane(v0, v1, v2, min_x, min_z, max_x, max_z) & 0xFF) != 0) {
                    mesh->cell_masks[tri_i] |= (u16)((1 << (cell_x + 8)) | (1 << cell_z));
                }
            }
        }

        if (mesh->cell_masks[tri_i] == 0U) {
            mesh->cell_masks[tri_i] = 0xFFFFU;
        }
    }
}

void Model_SyncMotionMaskIfActive(void * visual) {
    RenderVisualComponent *comp = Render_PtrAsVisual(visual);
    if (comp->hdr.parts.node_type == MODEL_ENTITY_STATIC_PROP_18) {
        Model_UpdateMotionMask(visual);
    }
}

void Model_TransformOffsetVector(void * visual) {
    RenderVisualComponent *comp = Render_PtrAsVisual(visual);
    Vec3s angles;
    RenderMatrix3x3f mtx;

    angles.x = (s16)(s32)(comp->rot.x * 651.8986f);
    angles.y = (s16)(s32)(comp->rot.y * 651.8986f);
    angles.z = (s16)(s32)(comp->rot.z * 651.8986f);
    Math_Matrix3x3FromEulerZYX(&angles, &mtx);
    Math_Matrix3x3TransformVec3InPlace(&mtx, &comp->sphere_center);
    Vec3_Add(&comp->pos, &comp->sphere_center, &comp->sphere_center);
}
