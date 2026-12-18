/* Modular unit render/model_assets: ModelAsset_LoadBankHeader, ModelAsset_LoadModelRange, ModelAsset_BuildDisplayList and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

void ModelAsset_LoadBankHeader(s32 bank_index) {
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();
    u32 stack_top = Memory_GetStackTop();
    u32 rom_hdr_off = registry[bank_index].rom_header_offset;
    RenderRomStageHeader *stage_hdr = Render_PtrAsStageHeader(Render_AllocTaggedPtr(0x30, 0x2D));
    RenderStageObjectPlacement *placements;
    u32 obj_count;
    u32 i;

    Dma_RomReadAligned((s32)(uintptr_t)(stage_hdr), Render_GetEngineRomOffset(rom_hdr_off), 0x30U);
    obj_count = stage_hdr->object_count;
    placements = Render_PtrAsStageObj(Render_AllocTaggedPtr((s32)(obj_count * 0x44U), 0x2D));
    Dma_RomReadAligned((s32)(uintptr_t)(placements), Render_GetEngineRomOffset(stage_hdr->rom_objects_offset), obj_count * 0x44U);

    for (i = 0; i < obj_count; i++) {
        RenderStageObjectPlacement *obj = &placements[i];
        RenderRomModelHeader rom_hdr = {0};
        s16 ref_bank = *obj->bank_ref;

        if ((ref_bank != (s16)bank_index) && (registry[ref_bank].bank_meta == NULL)) {
            ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), ref_bank, 0U);
        }
        Dma_RomReadAligned((s32)(uintptr_t)(&rom_hdr), Render_GetEngineRomOffset(obj->model_hdr.rom_offset), 0x20U);

        if ((rom_hdr.entity_type >= 0xDU) && (rom_hdr.entity_type < 0x12U)) {
            if (obj->param_3a != 0U) {
                s16 preset_bank = Render_GetPresetModelRef((s32)obj->param_3a)->bank_id;
                if ((preset_bank != -1) && (registry[preset_bank].bank_meta == NULL)) {
                    ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), preset_bank, 1U);
                }
            }
            {
                s16 lookup_bank = *Render_GetPropLookupEntry((s32)obj->param_38)->bank_id_ptr;
                if (registry[lookup_bank].bank_meta == NULL) {
                    ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), lookup_bank, 1U);
                }
            }
        } else if ((rom_hdr.entity_type >= 0x23U) && (rom_hdr.entity_type < 0x27U)) {
            if (obj->param_2c != 0U) {
                s16 preset_bank = Render_GetPresetModelRef((s32)obj->param_2c)->bank_id;
                if ((preset_bank != -1) && (registry[preset_bank].bank_meta == NULL)) {
                    ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), preset_bank, 1U);
                }
            }
            if (obj->param_30 != 0U) {
                s16 preset_bank = Render_GetPresetModelRef((s32)obj->param_30)->bank_id;
                if ((preset_bank != -1) && (registry[preset_bank].bank_meta == NULL)) {
                    ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), preset_bank, 1U);
                }
            }
            if (obj->param_34 != 0U) {
                ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), Render_GetBankTableEntry((s32)obj->param_34)->bank_id, 1U);
            }
            if (obj->param_36 != 0U) {
                ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), Render_GetBankTableEntry((s32)obj->param_36)->bank_id, 1U);
            }
            if (obj->param_38 != 0U) {
                ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), Render_GetBankTableEntry((s32)obj->param_38)->bank_id, 1U);
            }
            if (obj->param_3a != 0U) {
                ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), Render_GetBankTableEntry((s32)obj->param_3a)->bank_id, 1U);
            }
            if (obj->flags_3c != 0U) {
                ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), Render_GetBankTableEntry((s32)obj->flags_3c)->bank_id, 1U);
            }
        }
    }

    Memory_FreeTagged(placements, 0x2D);
    Memory_FreeTagged(stage_hdr, 0x2D);
    Memory_SetStackTop(stack_top);
}

void ModelAsset_LoadModelRange(s32 model_index, s16 bank_index, u8 flags) {
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();

    if (registry[bank_index].bank_meta == NULL) {
        u32 stack_top = Memory_GetStackTop();
        u32 rom_hdr_off = registry[bank_index].rom_header_offset;
        RenderRomStageHeader *stage_hdr = Render_PtrAsStageHeader(Render_AllocTaggedPtr(0x30, 0x17));
        u16 max_vtx = 0;
        u16 max_uv = 0;
        u16 max_col = 0;
        u16 max_cmd = 0;
        u32 obj_count;
        RenderStageObjectPlacement *placements;
        u8 *cmd_scratch;
        u8 *cmd_decomp;
        u8 *vtx_scratch;
        u8 *vtx_decomp;
        u8 *uv_scratch;
        u8 *uv_decomp;
        u8 *col_scratch;
        u8 *col_decomp;
        u32 i;

        Codec_StubA();
        registry[bank_index].entries = Render_PtrAsMeshDef(Render_AllocTaggedPtr((s32)(registry[bank_index].entry_count * 0x4CU), 0xA));
        memset(registry[bank_index].entries, 0, registry[bank_index].entry_count * 0x4CU);
        Dma_RomReadAligned((s32)(uintptr_t)(stage_hdr), Render_GetEngineRomOffset(rom_hdr_off), 0x30U);
        registry[bank_index].bank_meta = stage_hdr;
        obj_count = stage_hdr->object_count;
        placements = Render_PtrAsStageObj(Render_AllocTaggedPtr((s32)(obj_count * 0x44U), 0x2D));
        Dma_RomReadAligned((s32)(uintptr_t)(placements), Render_GetEngineRomOffset(stage_hdr->rom_objects_offset), obj_count * 0x44U);

        gModel_LoadAndBuildGeometry_Value_3 = 0.0f;
        gModel_LoadAndBuildGeometry_Value_2 = 0.0f;
        gModel_LoadAndBuildGeometry_Value_1 = 0.0f;
        WorldGeom_LoadCollisionMesh(Render_PtrAsU16(stage_hdr));

        for (i = 0; i < obj_count; i++) {
            RenderRomModelHeader rom_hdr = {0};
            Dma_RomReadAligned((s32)(uintptr_t)(&rom_hdr), Render_GetEngineRomOffset(placements[i].model_hdr.rom_offset), 0x20U);
            if (max_vtx < rom_hdr.vertex_count) {
                max_vtx = rom_hdr.vertex_count;
            }
            if (max_uv < rom_hdr.uv_count) {
                max_uv = rom_hdr.uv_count;
            }
            if (max_col < rom_hdr.color_count) {
                max_col = rom_hdr.color_count;
            }
            if (max_cmd < rom_hdr.cmd_size) {
                max_cmd = rom_hdr.cmd_size;
            }
        }

        cmd_scratch = Render_PtrAsU8(Render_AllocTaggedPtr((s32)max_cmd, 0x2D));
        cmd_decomp = Render_PtrAsU8(Render_AllocTaggedPtr((s32)max_cmd * 3, 0x2D));
        vtx_scratch = Render_PtrAsU8(Render_AllocTaggedPtr((s32)max_vtx * 0xC, 0x2D));
        vtx_decomp = Render_PtrAsU8(Render_AllocTaggedPtr((s32)max_vtx * 0xC, 0x2D));
        uv_scratch = Render_PtrAsU8(Render_AllocTaggedPtr((s32)max_uv * 4, 0x2D));
        uv_decomp = Render_PtrAsU8(Render_AllocTaggedPtr((s32)max_uv * 4, 0x2D));
        col_scratch = Render_PtrAsU8(Render_AllocTaggedPtr((s32)max_col * 4, 0x2D));
        col_decomp = Render_PtrAsU8(Render_AllocTaggedPtr((s32)max_col * 4, 0x2D));

        for (i = 0; i < obj_count; i++) {
            RenderStageObjectPlacement *obj = &placements[i];
            RenderModelMeshDef *entry = &registry[*obj->bank_ref].entries[obj->object_id];
            RenderRomModelHeader rom_hdr = {0};
            RenderModelRamHeader ram_hdr;

            entry->rom_geo_offset = obj->model_hdr.rom_offset;
            if ((gVideo_ClearFramebuffers_Flag != 0) && (gFrontend_SetupBackdropModel_Buffer[0] == 0)) {
                entry->usage_state = 0x80U;
            } else {
                entry->usage_state = 0U;
            }
            if (entry->usage_state == 0U) {
                gModelAsset_LoadModelRange_Buffer[0] = 1U;
            }

            Dma_RomReadAligned((s32)(uintptr_t)(&rom_hdr), Render_GetEngineRomOffset(obj->model_hdr.rom_offset), 0x20U);
            ram_hdr.vertex_count = rom_hdr.vertex_count;
            ram_hdr.uv_count = rom_hdr.uv_count;
            ram_hdr.color_count = rom_hdr.color_count;
            ram_hdr.cmd_size = rom_hdr.cmd_size;
            ram_hdr.entity_type = rom_hdr.entity_type;
            ram_hdr.morph_count = rom_hdr.morph_count;

            if (entry->loaded_flag != 0) {
                ram_hdr.vtx_data = NULL;
                ram_hdr.uv_data = NULL;
                ram_hdr.color_data = NULL;
                ram_hdr.cmd_data = NULL;
            } else {
                Dma_RomReadAligned((s32)(uintptr_t)(cmd_scratch), Render_GetEngineRomOffset(rom_hdr.rom_cmd_offset), rom_hdr.cmd_size);
                Dma_RomReadAligned((s32)(uintptr_t)(uv_scratch), Render_GetEngineRomOffset(rom_hdr.rom_uv_offset), (u32)rom_hdr.uv_count * 4U);
                Dma_RomReadAligned((s32)(uintptr_t)(col_scratch), Render_GetEngineRomOffset(rom_hdr.rom_color_offset), (u32)rom_hdr.color_count * 4U);
                Dma_RomReadAligned((s32)(uintptr_t)(vtx_scratch), Render_GetEngineRomOffset(rom_hdr.rom_vtx_offset), (u32)rom_hdr.vertex_count * 0xCU);

                if (Codec_GetEdDecompressedSize((s32)(uintptr_t)(vtx_scratch)) != 0) {
                    Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(vtx_decomp), (s32)(uintptr_t)(vtx_scratch));
                } else {
                    memcpy(vtx_decomp, vtx_scratch, (u32)rom_hdr.vertex_count * 0xCU);
                }
                if (Codec_GetEdDecompressedSize((s32)(uintptr_t)(cmd_scratch)) != 0) {
                    Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(cmd_decomp), (s32)(uintptr_t)(cmd_scratch));
                } else {
                    memcpy(cmd_decomp, cmd_scratch, rom_hdr.cmd_size);
                }
                if (Codec_GetEdDecompressedSize((s32)(uintptr_t)(uv_scratch)) != 0) {
                    Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(uv_decomp), (s32)(uintptr_t)(uv_scratch));
                } else {
                    memcpy(uv_decomp, uv_scratch, (u32)rom_hdr.uv_count * 4U);
                }
                if (Codec_GetEdDecompressedSize((s32)(uintptr_t)(col_scratch)) != 0) {
                    Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(col_decomp), (s32)(uintptr_t)(col_scratch));
                } else {
                    memcpy(col_decomp, col_scratch, (u32)rom_hdr.color_count * 4U);
                }

                ram_hdr.cmd_data = cmd_decomp;
                ram_hdr.vtx_data = Render_PtrAsVec3f(vtx_decomp);
                ram_hdr.uv_data = uv_decomp;
                ram_hdr.color_data = col_decomp;
            }

            obj->model_hdr.ram_hdr = &ram_hdr;
            Model_LoadAndBuildGeometry(model_index, Render_PtrAsU16(obj), (s8)flags, flags);
        }

        Memory_FreeTagged(cmd_scratch, 0x2D);
        Memory_FreeTagged(cmd_decomp, 0x2D);
        Memory_FreeTagged(vtx_scratch, 0x2D);
        Memory_FreeTagged(vtx_decomp, 0x2D);
        Memory_FreeTagged(uv_scratch, 0x2D);
        Memory_FreeTagged(uv_decomp, 0x2D);
        Memory_FreeTagged(col_scratch, 0x2D);
        Memory_FreeTagged(col_decomp, 0x2D);
        Codec_StubB();
        Memory_FreeTagged(placements, 0x2D);
        Memory_SetStackTop(stack_top);
    }
}

void ModelAsset_BuildDisplayList(void * model_entry) {
    RenderModelMeshDef *entry = Render_PtrAsMeshDef(model_entry);
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();

    if (entry->display_list == NULL) {
        f32 vtx_scale = 1.0f;
        RenderRomModelHeader rom_hdr = {0};
        RenderTexMetaEntry hdr_scratch[3];
        u8 *vtx_scratch = NULL;
        u8 *vtx_buf = NULL;
        u8 *uv_buf = NULL;
        u8 *col_buf = NULL;
        u8 *cmd_buf = NULL;
        u8 *cmd_alloc = NULL;
        u8 *shared_buf = NULL;

        if ((entry->flags_48 & 0x10U) != 0U) {
            vtx_scale = 64.0f;
        }
        Codec_StubA();
        Dma_RomReadAligned((s32)(uintptr_t)(&rom_hdr), Render_GetEngineRomOffset(entry->rom_geo_offset), 0x20U);

        if (entry->vtx_positions != NULL) {
            vtx_buf = Render_PtrAsU8(entry->vtx_positions);
        } else {
            vtx_scratch = Render_PtrAsU8(Render_AllocTaggedPtr((s32)rom_hdr.vertex_count * 0x18, 0x2D));
            if (vtx_scratch != NULL) {
                s32 comp_sz;
                Dma_RomReadAligned((s32)(uintptr_t)(&hdr_scratch), Render_GetEngineRomOffset(rom_hdr.rom_vtx_offset), 0x20U);
                comp_sz = Codec_GetEdCompressedSize((s32)(uintptr_t)(&hdr_scratch));
                if (comp_sz == 0) {
                    vtx_buf = vtx_scratch;
                    Dma_RomReadAligned((s32)(uintptr_t)(vtx_scratch), Render_GetEngineRomOffset(rom_hdr.rom_vtx_offset), (u32)rom_hdr.vertex_count * 0xCU);
                } else {
                    vtx_buf = vtx_scratch + ((u32)rom_hdr.vertex_count * 0xCU);
                    Dma_RomReadAligned((s32)(uintptr_t)(vtx_scratch), Render_GetEngineRomOffset(rom_hdr.rom_vtx_offset), (u32)comp_sz);
                    Codec_GetEdDecompressedSize((s32)(uintptr_t)(vtx_scratch));
                    Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(vtx_buf), (s32)(uintptr_t)(vtx_scratch));
                }
            }
        }

        if (vtx_buf != NULL) {
            u32 uv_bytes = (u32)rom_hdr.uv_count * 4U;
            u32 col_bytes = (u32)rom_hdr.color_count * 4U;
            shared_buf = Render_PtrAsU8(Render_AllocTaggedPtr((s32)((col_bytes * 2U) + (uv_bytes * 2U) + (u32)rom_hdr.cmd_size), 0x2D));
            if (shared_buf != NULL) {
                u8 *col_decomp = shared_buf + col_bytes;
                u8 *uv_scratch = col_decomp + col_bytes;
                u8 *uv_decomp = uv_scratch + uv_bytes;
                u8 *cmd_scratch = uv_decomp + uv_bytes;
                s32 comp_sz;
                s32 vtx_used = 0;
                s32 dl_used = 0;
                RenderRomStageHeader *bank_meta;
                u8 *dl_buf;

                Dma_RomReadAligned((s32)(uintptr_t)(&hdr_scratch), Render_GetEngineRomOffset(rom_hdr.rom_uv_offset), 0x20U);
                comp_sz = Codec_GetEdCompressedSize((s32)(uintptr_t)(&hdr_scratch));
                if (comp_sz == 0) {
                    uv_buf = uv_scratch;
                    Dma_RomReadAligned((s32)(uintptr_t)(uv_scratch), Render_GetEngineRomOffset(rom_hdr.rom_uv_offset), uv_bytes);
                } else {
                    uv_buf = uv_decomp;
                    Dma_RomReadAligned((s32)(uintptr_t)(uv_scratch), Render_GetEngineRomOffset(rom_hdr.rom_uv_offset), (u32)comp_sz);
                    Codec_GetEdDecompressedSize((s32)(uintptr_t)(uv_scratch));
                    Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(uv_buf), (s32)(uintptr_t)(uv_scratch));
                }

                Dma_RomReadAligned((s32)(uintptr_t)(&hdr_scratch), Render_GetEngineRomOffset(rom_hdr.rom_color_offset), 0x20U);
                comp_sz = Codec_GetEdCompressedSize((s32)(uintptr_t)(&hdr_scratch));
                if (comp_sz == 0) {
                    col_buf = shared_buf;
                    Dma_RomReadAligned((s32)(uintptr_t)(shared_buf), Render_GetEngineRomOffset(rom_hdr.rom_color_offset), col_bytes);
                } else {
                    col_buf = col_decomp;
                    Dma_RomReadAligned((s32)(uintptr_t)(shared_buf), Render_GetEngineRomOffset(rom_hdr.rom_color_offset), (u32)comp_sz);
                    Codec_GetEdDecompressedSize((s32)(uintptr_t)(shared_buf));
                    Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(col_buf), (s32)(uintptr_t)(shared_buf));
                }

                Dma_RomReadAligned((s32)(uintptr_t)(&hdr_scratch), Render_GetEngineRomOffset(rom_hdr.rom_cmd_offset), 0x20U);
                comp_sz = Codec_GetEdCompressedSize((s32)(uintptr_t)(&hdr_scratch));
                if (comp_sz == 0) {
                    cmd_buf = cmd_scratch;
                    Dma_RomReadAligned((s32)(uintptr_t)(cmd_scratch), Render_GetEngineRomOffset(rom_hdr.rom_cmd_offset), (u32)rom_hdr.cmd_size);
                } else {
                    Dma_RomReadAligned((s32)(uintptr_t)(cmd_scratch), Render_GetEngineRomOffset(rom_hdr.rom_cmd_offset), (u32)comp_sz);
                    cmd_alloc = Render_PtrAsU8(Render_AllocTaggedPtr(Codec_GetEdDecompressedSize((s32)(uintptr_t)(cmd_scratch)), 0x2D));
                    if (cmd_alloc != NULL) {
                        Codec_DecompressEdToBuffer((u32)(s32)(uintptr_t)(cmd_alloc), (s32)(uintptr_t)(cmd_scratch));
                        cmd_buf = cmd_alloc;
                    }
                }

                if (cmd_buf != NULL) {
                    u32 bank_idx = entry->room_portal_word >> 20;
                    bank_meta = registry[bank_idx].bank_meta;
                    Render_BuildMaterialDisplayList(
                        Render_PtrAsU16(cmd_buf),
                        Render_PtrAsU16(vtx_buf),
                        Render_PtrAsU16(uv_buf),
                        Render_PtrAsU16(col_buf),
                        (s32)entry->loaded_flag,
                        vtx_scale,
                        (s32)(uintptr_t)(bank_meta->anim_slots.ptr),
                        (s32)(uintptr_t)(bank_meta->tex_slots.ptr),
                        0,
                        &vtx_used,
                        &dl_used);
                    dl_buf = Render_PtrAsU8(Render_AllocTaggedPtr((vtx_used * 0x10) + (dl_used * 8), 0x2E));
                    if (dl_buf != NULL) {
                        Render_SetActiveTexTablePtr(dl_buf + (dl_used * 8), dl_buf);
                        entry->display_list = dl_buf;
                        Render_BuildMaterialDisplayList(
                            Render_PtrAsU16(cmd_buf),
                            Render_PtrAsU16(vtx_buf),
                            Render_PtrAsU16(uv_buf),
                            Render_PtrAsU16(col_buf),
                            (s32)entry->loaded_flag,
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

        if (cmd_alloc != NULL) {
            Memory_FreeTagged(cmd_alloc, 0x2D);
        }
        if (entry->vtx_positions == NULL) {
            Memory_FreeTagged(vtx_scratch, 0x2D);
        }
        if (shared_buf != NULL) {
            Memory_FreeTagged(shared_buf, 0x2D);
        }
        Codec_StubB();
    }
}

void ModelAsset_UnloadUnusedBanks(s8 force_unload) {
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();
    u32 i;

    if (gModelAsset_LoadModelRange_Buffer[0] != 0U) {
        for (i = 0; i < gAnimBank_ResetAllSlots_State; i++) {
            if (registry[i].bank_meta != NULL) {
                RenderModelMeshDef *entries = registry[i].entries;
                u32 j;
                for (j = 0; j < registry[i].entry_count; j++) {
                    u8 state = entries[j].usage_state;
                    if ((state & 0x80U) == 0U) {
                        if (state != 0U) {
                            u8 next_state = (u8)(state - 1U);
                            entries[j].usage_state = next_state;
                            if (next_state == 0U) {
                                Memory_FreeTagged(entries[j].display_list, 0x2E);
                                entries[j].display_list = NULL;
                            } else if ((force_unload != 0) && (next_state >= 5U)) {
                                entries[j].usage_state = 0U;
                            }
                        }
                    }
                }
            }
        }
    }
}

void ModelAsset_UnloadBank(s32 bank_index) {
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();
    s32 can_free = 1;

    if (registry[bank_index].bank_meta != NULL) {
        RenderModelMeshDef *entries = registry[bank_index].entries;
        u32 j;
        for (j = 0; j < registry[bank_index].entry_count; j++) {
            if (entries[j].display_list != NULL) {
                if (entries[j].usage_state >= 5U) {
                    entries[j].usage_state = 4U;
                }
                can_free = 0;
            }
        }
        if (can_free != 0) {
            RenderRomStageHeader *bank_meta = registry[bank_index].bank_meta;
            Memory_FreeTagged(registry[bank_index].entries, 0xA);
            Memory_FreeTagged(Render_U32AsPtr(bank_meta->tex_slots.ptr[0].offset_or_ptr), 0x1B);
            Memory_FreeTagged(Render_U32AsPtr(bank_meta->anim_slots.ptr[0].data_offset), 0x1A);
            Memory_FreeTagged(bank_meta->tex_slots.ptr, 0x18);
            Memory_FreeTagged(bank_meta->anim_slots.ptr, 0x1A);
            registry[bank_index].bank_meta = NULL;
        }
    }
}

void ModelAsset_AttachToActor(void * actor, s32 entry_index, s32 bank_index) {
    RenderActorNode *act = Render_PtrAsActorNode(actor);
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();

    if ((entry_index >= 0) && (bank_index >= 0) &&
        (registry[bank_index].bank_meta != NULL) &&
        ((u32)entry_index < registry[bank_index].entry_count) &&
        (entry_index != -1)) {
        RenderModelMeshDef *entry = &registry[bank_index].entries[entry_index];
        if (entry->loaded_flag != 0U) {
            act->mesh_bounds = entry;
            act->hit_radius = entry->sphere_radius;
            act->extra_byte_7e = entry->loaded_flag;
            return;
        }
    }
    act->mesh_bounds = NULL;
}

void ModelAsset_SetVisualEntry(void * visual, s32 entry_index, s32 bank_index) {
    RenderVisualComponent *comp = Render_PtrAsVisual(visual);
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();

    if ((entry_index >= 0) && (bank_index >= 0) &&
        (registry[bank_index].bank_meta != NULL) &&
        ((u32)entry_index < registry[bank_index].entry_count)) {
        RenderModelMeshDef *entry = &registry[bank_index].entries[entry_index];
        if (entry->loaded_flag != 0U) {
            comp->owner_room = Render_PtrAsVisual(entry);
        }
    }
}

s32 ModelAsset_GetEntry(s32 entry_index, s32 bank_index) {
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();

    if ((entry_index >= 0) && (bank_index >= 0) &&
        (registry[bank_index].bank_meta != NULL) &&
        ((u32)entry_index < registry[bank_index].entry_count)) {
        RenderModelMeshDef *entry = &registry[bank_index].entries[entry_index];
        if (entry->loaded_flag != 0U) {
            return (s32)(uintptr_t)(entry);
        }
    }
    return 0;
}

s32 ModelAsset_FindEntry(s32 entry_index, s32 bank_index) {
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();

    if ((entry_index >= 0) && (bank_index >= 0) &&
        (registry[bank_index].bank_meta != NULL) &&
        ((u32)entry_index < registry[bank_index].entry_count)) {
        RenderModelMeshDef *entry = &registry[bank_index].entries[entry_index];
        if (entry->loaded_flag != 0U) {
            return (s32)(uintptr_t)(entry);
        }
    }
    return 0;
}

s32 ModelAsset_GetBoneTable(s32 bank_index) {
    if (bank_index >= 0) {
        RenderRomStageHeader *bank_meta = Render_GetBankRegistry()[bank_index].bank_meta;
        if (bank_meta != NULL) {
            return (s32)(uintptr_t)(bank_meta->tex_slots.ptr);
        }
    }
    return 0;
}

s32 ModelAsset_GetAnimTable(s32 bank_index) {
    if (bank_index >= 0) {
        RenderRomStageHeader *bank_meta = Render_GetBankRegistry()[bank_index].bank_meta;
        if (bank_meta != NULL) {
            return (s32)(uintptr_t)(bank_meta->anim_slots.ptr);
        }
    }
    return 0;
}

void ModelAsset_PreloadBankList(s16 * bank_ids) {
    s16 *cursor = bank_ids;
    while (*cursor >= 0) {
        s16 bank_id = *cursor;
        ModelAsset_LoadBankHeader((s32)bank_id);
        cursor++;
        ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), bank_id, 1U);
    }
}
