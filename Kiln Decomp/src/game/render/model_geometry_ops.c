/* Modular unit render/model_geometry_ops: Model_LoadAndBuildGeometry. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Model_LoadAndBuildGeometry(s32 rom_offset, u16 * model_header, s8 tex_bank, u8 flags) {
    RenderVisualComponent **out_visual = Render_PtrAsVisualPtr(Render_S32AsPtr(rom_offset));
    RenderStageObjectPlacement *desc = Render_ModelHeaderArgAsPlacement(model_header);
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();
    s16 bank_idx = *desc->bank_ref;
    RenderModelMeshDef *entries = registry[bank_idx].entries;
    RenderModelMeshDef *entry = &entries[desc->object_id];
    RenderModelRamHeader *ram_hdr = desc->model_hdr.ram_hdr;
    u8 entity_type = ram_hdr->entity_type;
    s32 mat_flags = 1;
    s8 build_dl_flag = 1;
    f32 vtx_scale = 1.0f;
    s32 is_scene_room = 0;

    (void)flags;

    entry->room_portal_word = (entry->room_portal_word & 0xFFF0000FU) | (((u32)desc->object_id & 0xFFFFU) << 4);
    entry->room_portal_word = (entry->room_portal_word & 0x000FFFFFU) | (((u32)(s32)bank_idx) << 20);
    entry->model_flag = (u8)desc->param_3a;

    switch ((ModelEntityType)entity_type) {
    case MODEL_ENTITY_LOOP_PROP:
    case MODEL_ENTITY_MOVER_0E:
    case MODEL_ENTITY_MOVER_01:
    case MODEL_ENTITY_MOVER_02:
    case MODEL_ENTITY_MOVER_06:
    case MODEL_ENTITY_MOVER_03:
    case MODEL_ENTITY_PLAYER_SPAWN_2:
    case MODEL_ENTITY_PLAYER_SPAWN_4:
    case MODEL_ENTITY_ANIM_STATIC_14:
    case MODEL_ENTITY_ANIM_STATIC_15:
    case MODEL_ENTITY_STATIC_PROP_18:
    case MODEL_ENTITY_STATIC_PROP_19:
    case MODEL_ENTITY_STATIC_PROP_1B:
    case MODEL_ENTITY_INTERACT_1E:
    case MODEL_ENTITY_INTERACT_1F:
    case MODEL_ENTITY_COND_PROP_21:
    case MODEL_ENTITY_DYNAMIC_OBJ_22:
    case MODEL_ENTITY_DOOR_27:
    case MODEL_ENTITY_PROP_3C:
    case MODEL_ENTITY_PROP_3D:
    case MODEL_ENTITY_PROP_3E:
    case MODEL_ENTITY_PROP_40:
    case MODEL_ENTITY_EXT_OBJ_42:
    case MODEL_ENTITY_EXT_OBJ_43:
    case MODEL_ENTITY_EXT_OBJ_44:
    case MODEL_ENTITY_EXT_OBJ_45:
    case MODEL_ENTITY_EXT_OBJ_46:
    case MODEL_ENTITY_EXT_OBJ_47:
    case MODEL_ENTITY_EXT_OBJ_48:
    case MODEL_ENTITY_EXT_OBJ_49:
    case MODEL_ENTITY_LIGHT_MARKER_4D:
    case MODEL_ENTITY_EXT_OBJ_4F:
    case MODEL_ENTITY_EXT_OBJ_50:
    case MODEL_ENTITY_PROP_52:
    case MODEL_ENTITY_PROP_53:
    case MODEL_ENTITY_PROP_68:
    case MODEL_ENTITY_INTERACT_84:
    case MODEL_ENTITY_INTERACT_85:
    case MODEL_ENTITY_DOOR_86:
    case MODEL_ENTITY_PROP_87:
    case MODEL_ENTITY_INTERACT_88:
    case MODEL_ENTITY_INTERACT_89:
    case MODEL_ENTITY_DOOR_8A:
    case MODEL_ENTITY_PROP_8B:
    case MODEL_ENTITY_PROP_8C:
    case MODEL_ENTITY_PROP_99:
    case MODEL_ENTITY_PROP_9A:
    case MODEL_ENTITY_PROP_9B:
    case MODEL_ENTITY_PROP_9C:
    case MODEL_ENTITY_PROP_9D:
    case MODEL_ENTITY_PROP_9E:
    case MODEL_ENTITY_PROP_C8:
    case MODEL_ENTITY_PROP_CB:
        is_scene_room = 0;
        break;
    default:
        /* Check the exact 15 scene-prop types routed to scene allocation (.L800412F0). */
        if ((entity_type == MODEL_ENTITY_ANIM_STATIC_14) ||
            (entity_type == MODEL_ENTITY_ANIM_STATIC_15) ||
            (entity_type == MODEL_ENTITY_STATIC_PROP_18) ||
            (entity_type == MODEL_ENTITY_STATIC_PROP_19) ||
            (entity_type == MODEL_ENTITY_STATIC_PROP_1B) ||
            (entity_type == MODEL_ENTITY_INTERACT_1E) ||
            (entity_type == MODEL_ENTITY_INTERACT_1F) ||
            (entity_type == MODEL_ENTITY_COND_PROP_21) ||
            (entity_type == MODEL_ENTITY_DYNAMIC_OBJ_22) ||
            (entity_type == MODEL_ENTITY_DOOR_27) ||
            (entity_type == MODEL_ENTITY_PROP_3C) ||
            (entity_type == MODEL_ENTITY_PROP_3D) ||
            (entity_type == MODEL_ENTITY_PROP_3E) ||
            (entity_type == MODEL_ENTITY_PROP_40) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_42) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_43) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_44) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_45) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_46) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_47) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_48) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_49) ||
            (entity_type == MODEL_ENTITY_LIGHT_MARKER_4D) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_4F) ||
            (entity_type == MODEL_ENTITY_EXT_OBJ_50) ||
            (entity_type == MODEL_ENTITY_PROP_52) ||
            (entity_type == MODEL_ENTITY_PROP_53) ||
            (entity_type == MODEL_ENTITY_PROP_68) ||
            (entity_type == MODEL_ENTITY_INTERACT_84) ||
            (entity_type == MODEL_ENTITY_INTERACT_85) ||
            (entity_type == MODEL_ENTITY_DOOR_86) ||
            (entity_type == MODEL_ENTITY_PROP_87) ||
            (entity_type == MODEL_ENTITY_INTERACT_88) ||
            (entity_type == MODEL_ENTITY_INTERACT_89) ||
            (entity_type == MODEL_ENTITY_DOOR_8A) ||
            (entity_type == MODEL_ENTITY_PROP_8B) ||
            (entity_type == MODEL_ENTITY_PROP_8C) ||
            (entity_type == MODEL_ENTITY_PROP_99) ||
            (entity_type == MODEL_ENTITY_PROP_9A) ||
            (entity_type == MODEL_ENTITY_PROP_9B) ||
            (entity_type == MODEL_ENTITY_PROP_9C) ||
            (entity_type == MODEL_ENTITY_PROP_9D) ||
            (entity_type == MODEL_ENTITY_PROP_9E) ||
            (entity_type == MODEL_ENTITY_PROP_C8) ||
            (entity_type == MODEL_ENTITY_PROP_CB)) {
            is_scene_room = 1;
        }
        break;
    }

    if ((entity_type == MODEL_ENTITY_ANIM_STATIC_14) ||
        (entity_type == MODEL_ENTITY_ANIM_STATIC_15) ||
        (entity_type == MODEL_ENTITY_STATIC_PROP_18) ||
        (entity_type == MODEL_ENTITY_STATIC_PROP_19) ||
        (entity_type == MODEL_ENTITY_STATIC_PROP_1B) ||
        (entity_type == MODEL_ENTITY_INTERACT_1E) ||
        (entity_type == MODEL_ENTITY_INTERACT_1F) ||
        (entity_type == MODEL_ENTITY_COND_PROP_21) ||
        (entity_type == MODEL_ENTITY_DYNAMIC_OBJ_22) ||
        (entity_type == MODEL_ENTITY_DOOR_27) ||
        (entity_type == MODEL_ENTITY_PROP_3C) ||
        (entity_type == MODEL_ENTITY_PROP_3D) ||
        (entity_type == MODEL_ENTITY_PROP_3E) ||
        (entity_type == MODEL_ENTITY_PROP_40) ||
        (entity_type == MODEL_ENTITY_PROP_68)) {
        is_scene_room = 1;
    } else if ((entity_type == MODEL_ENTITY_EXT_OBJ_42) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_43) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_44) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_45) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_46) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_47) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_48) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_49) ||
               (entity_type == MODEL_ENTITY_LIGHT_MARKER_4D) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_4F) ||
               (entity_type == MODEL_ENTITY_EXT_OBJ_50) ||
               (entity_type == MODEL_ENTITY_PROP_52) ||
               (entity_type == MODEL_ENTITY_PROP_53) ||
               (entity_type == MODEL_ENTITY_INTERACT_84) ||
               (entity_type == MODEL_ENTITY_INTERACT_85) ||
               (entity_type == MODEL_ENTITY_DOOR_86) ||
               (entity_type == MODEL_ENTITY_PROP_87) ||
               (entity_type == MODEL_ENTITY_INTERACT_88) ||
               (entity_type == MODEL_ENTITY_INTERACT_89) ||
               (entity_type == MODEL_ENTITY_DOOR_8A) ||
               (entity_type == MODEL_ENTITY_PROP_8B) ||
               (entity_type == MODEL_ENTITY_PROP_8C) ||
               (entity_type == MODEL_ENTITY_PROP_99) ||
               (entity_type == MODEL_ENTITY_PROP_9A) ||
               (entity_type == MODEL_ENTITY_PROP_9B) ||
               (entity_type == MODEL_ENTITY_PROP_9C) ||
               (entity_type == MODEL_ENTITY_PROP_9D) ||
               (entity_type == MODEL_ENTITY_PROP_9E) ||
               (entity_type == MODEL_ENTITY_PROP_C8) ||
               (entity_type == MODEL_ENTITY_PROP_CB)) {
        is_scene_room = 1;
    }

    if (is_scene_room != 0) {
        RenderVisualComponent *comp;
        s32 is_ext = 0;

        if ((tex_bank & 0xFF) == 0) {
            return;
        }
        switch ((ModelEntityType)entity_type) {
        case MODEL_ENTITY_DYNAMIC_OBJ_22:
        case MODEL_ENTITY_EXT_OBJ_42:
        case MODEL_ENTITY_EXT_OBJ_43:
        case MODEL_ENTITY_EXT_OBJ_44:
        case MODEL_ENTITY_EXT_OBJ_45:
        case MODEL_ENTITY_EXT_OBJ_46:
        case MODEL_ENTITY_EXT_OBJ_47:
        case MODEL_ENTITY_EXT_OBJ_48:
        case MODEL_ENTITY_EXT_OBJ_49:
        case MODEL_ENTITY_EXT_OBJ_4F:
        case MODEL_ENTITY_EXT_OBJ_50:
            is_ext = 1;
            break;
        default:
            is_ext = 0;
            break;
        }

        comp = Render_PtrAsVisual(VisualComponent_Alloc((s32)(uintptr_t)(*out_visual), is_ext));
        *out_visual = comp;
        comp->mesh_def = entry;
        comp->pos = desc->pos;
        if (is_ext != 0) {
            gModel_LoadAndBuildGeometry_Value_1 = comp->pos.x;
            gModel_LoadAndBuildGeometry_Value_2 = comp->pos.y;
            gModel_LoadAndBuildGeometry_Value_3 = comp->pos.z;
        } else {
            Vec3_Zero(&gModel_LoadAndBuildGeometry_Value_1);
        }
        comp->rot.x = desc->rot_deg.x * 0.017453292f;
        comp->rot.y = desc->rot_deg.y * 0.017453292f;
        comp->rot.z = desc->rot_deg.z * 0.017453292f;
        comp->display_flags = (u32)Model_GetDisplayFlags(desc);
        comp->aux_54.max_speed = 0.0f;
        if ((desc->flags_3c & 0x10000U) != 0U) {
            comp->aux_54.max_speed += 5.0f;
        }
        if ((desc->flags_3c & 0x20000U) != 0U) {
            comp->aux_54.max_speed += 10.0f;
        }

        {
            s32 mat_tmp = mat_flags;
            s32 dl_tmp = (s32)build_dl_flag;
            Model_UpdateKeyframePlayback(desc, comp, &mat_tmp, &dl_tmp);
            mat_flags = mat_tmp;
            build_dl_flag = (s8)dl_tmp;
        }
        if ((desc->flags_3c & 0x2000U) != 0U) {
            Render_OrMotionShift23(comp, 0x10U);
        }

        if (entry->loaded_flag == 0) {
            RenderModelMeshDef local_mesh = *entry;
            s32 vtx_cnt_tmp = 0;
            s32 tri_cnt_tmp = 0;
            s32 mode_tmp = 0;
            u16 i;

            Model_CountBoneCommands(Render_PtrAsU8(ram_hdr->cmd_data), &vtx_cnt_tmp, &tri_cnt_tmp, &mode_tmp);
            local_mesh.tri_count = (u16)tri_cnt_tmp;
            local_mesh.vertex_count = ram_hdr->vertex_count;
            entry->loaded_flag = 1;
            local_mesh.vtx_positions = Render_PtrAsVec3f(Render_AllocTaggedPtr((s32)ram_hdr->vertex_count * 0xC, 2));
            if ((mode_tmp == 1) || (mode_tmp == 2)) {
                local_mesh.flags_48 |= 4U;
                local_mesh.tri_indices = Render_AllocTaggedPtr((s32)local_mesh.tri_count * 6, 4);
            } else {
                local_mesh.flags_48 |= 8U;
                local_mesh.tri_indices = Render_AllocTaggedPtr((s32)local_mesh.tri_count * 3, 3);
            }
            local_mesh.cell_masks = Render_PtrAsU16(Render_AllocTaggedPtr((s32)local_mesh.tri_count * 2, 5));
            for (i = 0; i < ram_hdr->vertex_count; i++) {
                Vec3_Add(&gModel_LoadAndBuildGeometry_Value_1, &ram_hdr->vtx_data[i], &local_mesh.vtx_positions[i]);
            }
            Model_BuildBoneHierarchy(&local_mesh, Render_PtrAsU8(ram_hdr->cmd_data), local_mesh.cell_masks);
            comp->mesh_def = entry;
            entry->vertex_count = ram_hdr->vertex_count;
            Model_ComputeWorldAabb(&local_mesh, &comp->sphere_center.x, &local_mesh.bounds_min[0], 0);
            entry->sphere_center = comp->sphere_center;
            entry->sphere_radius = comp->sphere_radius;
            Model_InterpolateMeshVertices(&local_mesh);
            *entry = local_mesh;
            Model_TransformOffsetVector(comp);
            if (vtx_scale != 1.0f) {
                entry->flags_48 |= 0x10U;
            }
            entry->loaded_flag = (u8)mat_flags;
            if (((entry->usage_state & 0x80U) != 0U) && (build_dl_flag != 0)) {
                RenderRomStageHeader *bank_meta = registry[bank_idx].bank_meta;
                if (bank_meta != NULL) {
                    s32 vtx_used = 0;
                    s32 dl_used = 0;
                    u8 *dl_buf;
                    Render_BuildMaterialDisplayList(
                        Render_PtrAsU16(ram_hdr->cmd_data),
                        Render_PtrAsU16(entry->vtx_positions),
                        Render_PtrAsU16(ram_hdr->uv_data),
                        Render_PtrAsU16(ram_hdr->color_data),
                        mat_flags,
                        vtx_scale,
                        (s32)(uintptr_t)(bank_meta->anim_slots.ptr),
                        (s32)(uintptr_t)(bank_meta->tex_slots.ptr),
                        0,
                        &vtx_used,
                        &dl_used);
                    dl_buf = Render_PtrAsU8(Render_AllocTaggedPtr((vtx_used * 0x10) + (dl_used * 8), 0x2E));
                    Render_SetActiveTexTablePtr(dl_buf + (dl_used * 8), dl_buf);
                    entry->display_list = dl_buf;
                    Render_BuildMaterialDisplayList(
                        Render_PtrAsU16(ram_hdr->cmd_data),
                        Render_PtrAsU16(entry->vtx_positions),
                        Render_PtrAsU16(ram_hdr->uv_data),
                        Render_PtrAsU16(ram_hdr->color_data),
                        mat_flags,
                        vtx_scale,
                        (s32)(uintptr_t)(bank_meta->anim_slots.ptr),
                        (s32)(uintptr_t)(bank_meta->tex_slots.ptr),
                        1,
                        NULL,
                        NULL);
                    if (gModel_LoadAndBuildGeometry_Flag != 0) {
                        entry->usage_state |= 0x80U;
                    }
                }
            }
            Model_SyncMotionMaskIfActive(comp);
        } else {
            comp->sphere_center = entry->sphere_center;
            comp->sphere_radius = entry->sphere_radius;
            comp->mesh_def = entry;
            comp->pos = desc->pos;
            comp->rot.x = desc->rot_deg.x * 0.017453292f;
            comp->rot.y = desc->rot_deg.y * 0.017453292f;
            comp->rot.z = desc->rot_deg.z * 0.017453292f;
            Model_TransformOffsetVector(comp);
            Model_SyncMotionMaskIfActive(comp);
        }
    } else if (entry->loaded_flag == 0) {
        s32 vtx_cnt_tmp = 0;
        s32 tri_cnt_tmp = 0;
        s32 mode_tmp = 0;
        s32 use_full_mesh = 0;

        Model_CountBoneCommands(Render_PtrAsU8(ram_hdr->cmd_data), &vtx_cnt_tmp, &tri_cnt_tmp, &mode_tmp);
        entry->loaded_flag = 1;

        switch ((ModelEntityType)entity_type) {
        case MODEL_ENTITY_MAT_73:
            desc->flags_3c |= 0x1000U;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_74:
            desc->flags_3c |= 0x1000U;
            mat_flags = 1;
            use_full_mesh = 0;
            break;
        case MODEL_ENTITY_MAT_75:
        case MODEL_ENTITY_MAT_76:
            desc->flags_3c |= 0x1000U;
            mat_flags = (entity_type == MODEL_ENTITY_MAT_75) ? 0xC : 4;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_77:
            desc->flags_3c |= 0x1000U;
            mat_flags = 5;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_78:
            desc->flags_3c |= 0x1000U;
            mat_flags = 6;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_PICKUP_EX:
            desc->flags_3c |= 0x1000U;
            use_full_mesh = 0;
            break;
        case MODEL_ENTITY_FOG_SKY_29:
        case MODEL_ENTITY_FOG_SKY_2A:
        case MODEL_ENTITY_MODEL_ENTRY_2B:
            mat_flags = 1;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MODEL_ENTRY_79:
            mat_flags = 3;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_30:
        case MODEL_ENTITY_SECURITY_CAM:
        case MODEL_ENTITY_STAGE_MENU:
        case MODEL_ENTITY_HUD_PROMPT:
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_31:
            mat_flags = 1;
            use_full_mesh = 0;
            break;
        case MODEL_ENTITY_MAT_32:
            mat_flags = 0xC;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_33:
            mat_flags = 4;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_34:
        case MODEL_ENTITY_MAT_51:
        case MODEL_ENTITY_MODEL_ENTRY_7A:
        case MODEL_ENTITY_WATER_SPLASH:
            mat_flags = 5;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_35:
            mat_flags = 6;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_55:
            mat_flags = 9;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_80:
            mat_flags = 5;
            use_full_mesh = 0;
            break;
        case MODEL_ENTITY_MAT_97:
            mat_flags = 0xA;
            use_full_mesh = 1;
            break;
        case MODEL_ENTITY_MAT_C7:
            mat_flags = 0xF;
            use_full_mesh = 1;
            break;
        default:
            use_full_mesh = 0;
            break;
        }

        if ((desc->flags_3c & 0x1000U) != 0U) {
            vtx_scale = 64.0f;
        }
        entry->vertex_count = ram_hdr->vertex_count;
        entry->tri_count = (u16)tri_cnt_tmp;

        if (use_full_mesh != 0) {
            Model_TransformBoxByMatrix((s32)ram_hdr->vertex_count, &ram_hdr->vtx_data->x, &entry->sphere_center, &entry->bounds_min);
        } else {
            u16 i;
            entry->vtx_positions = Render_PtrAsVec3f(Render_AllocTaggedPtr((s32)ram_hdr->vertex_count * 0xC, 2));
            if ((mode_tmp == 1) || (mode_tmp == 2)) {
                entry->flags_48 |= 4U;
                entry->tri_indices = Render_AllocTaggedPtr((s32)entry->tri_count * 6, 4);
            } else {
                entry->flags_48 |= 8U;
                entry->tri_indices = Render_AllocTaggedPtr((s32)entry->tri_count * 3, 3);
            }
            entry->cell_masks = Render_PtrAsU16(Render_AllocTaggedPtr((s32)entry->tri_count * 2, 5));
            for (i = 0; i < ram_hdr->vertex_count; i++) {
                Vec3_Copy(&ram_hdr->vtx_data[i], &entry->vtx_positions[i]);
            }
            Model_BuildBoneHierarchy(entry, Render_PtrAsU8(ram_hdr->cmd_data), entry->cell_masks);
            Model_ComputeOrientedAabb(entry, &entry->sphere_center.x, &entry->bounds_min[0], 0);
            Model_InterpolateMeshVertices(entry);
        }

        if (vtx_scale != 1.0f) {
            entry->flags_48 |= 0x10U;
        }
        entry->loaded_flag = (u8)mat_flags;

        if ((entry->usage_state & 0x80U) != 0U) {
            RenderRomStageHeader *bank_meta = registry[bank_idx].bank_meta;
            if (bank_meta != NULL) {
                s32 vtx_used = 0;
                s32 dl_used = 0;
                u8 *dl_buf;
                Render_BuildMaterialDisplayList(
                    Render_PtrAsU16(ram_hdr->cmd_data),
                    Render_PtrAsU16(ram_hdr->vtx_data),
                    Render_PtrAsU16(ram_hdr->uv_data),
                    Render_PtrAsU16(ram_hdr->color_data),
                    mat_flags,
                    vtx_scale,
                    (s32)(uintptr_t)(bank_meta->anim_slots.ptr),
                    (s32)(uintptr_t)(bank_meta->tex_slots.ptr),
                    0,
                    &vtx_used,
                    &dl_used);
                dl_buf = Render_PtrAsU8(Render_AllocTaggedPtr((vtx_used * 0x10) + (dl_used * 8), 0x2E));
                Render_SetActiveTexTablePtr(dl_buf + (dl_used * 8), dl_buf);
                entry->display_list = dl_buf;
                Render_BuildMaterialDisplayList(
                    Render_PtrAsU16(ram_hdr->cmd_data),
                    Render_PtrAsU16(ram_hdr->vtx_data),
                    Render_PtrAsU16(ram_hdr->uv_data),
                    Render_PtrAsU16(ram_hdr->color_data),
                    mat_flags,
                    vtx_scale,
                    (s32)(uintptr_t)(bank_meta->anim_slots.ptr),
                    (s32)(uintptr_t)(bank_meta->tex_slots.ptr),
                    1,
                    NULL,
                    NULL);
                if (gModel_LoadAndBuildGeometry_Flag != 0) {
                    entry->usage_state |= 0x80U;
                }
            }
        }
    }
}
