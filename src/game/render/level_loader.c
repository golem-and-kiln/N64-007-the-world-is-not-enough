/* Modular unit render/level_loader: LevelLoader_LoadStageGeometry, LevelLoader_ResetEngineState, LevelLoader_SetStageAndReset and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

void LevelLoader_LoadStageGeometry(s32 world_root, s16 stage_id) {
    u32 stack_top = Memory_GetStackTop();
    RenderBankRegistrySlot *registry = Render_GetBankRegistry();
    RenderRomStageHeader *stage_hdr = registry[stage_id].bank_meta;
    s32 skip_spawns = (gAnim_InitActorRig_Buffer[0] != 0U) ? 1 : 0;
    s32 obj_count = (s32)stage_hdr->object_count;
    RenderStageObjectPlacement *placements_base = Render_PtrAsStageObj(Render_AllocTaggedPtr(obj_count * 0x44, 0x2D));
    RenderStageObjectPlacement *obj = placements_base;
    s32 remaining = obj_count;
    f64 deg_to_turn = Render_GetDegreeToTurnScale();

    (void)world_root;
    Dma_RomReadAligned((s32)(uintptr_t)(placements_base), Render_GetEngineRomOffset(stage_hdr->rom_objects_offset), (u32)obj_count * 0x44U);

    while (remaining > 0) {
        s16 bank_idx = *obj->bank_ref;
        RenderModelMeshDef *bank_entries = registry[bank_idx].entries;
        void *points = NULL;
        RenderActorNode *spawned = NULL;
        RenderRomModelHeader rom_hdr = {0};
        Vec3f pos;
        Vec3f rot;
        s32 mover_mode = -1;

        if (obj->rom_points_offset != 0U) {
            u32 pts_bytes = (u32)obj->point_count * 0x18U;
            points = Render_AllocTaggedPtr((s32)pts_bytes, 0x1F);
            Dma_RomReadAligned((s32)(uintptr_t)(points), Render_GetEngineRomOffset(obj->rom_points_offset), pts_bytes);
        }

        Dma_RomReadAligned((s32)(uintptr_t)(&rom_hdr), Render_GetEngineRomOffset(obj->model_hdr.rom_offset), 0x20U);
        pos = obj->pos;
        rot.x = (f32)((f64)obj->rot_deg.x * deg_to_turn);
        rot.y = (f32)((f64)obj->rot_deg.y * deg_to_turn);
        rot.z = (f32)((f64)obj->rot_deg.z * deg_to_turn);

        switch ((ModelEntityType)rom_hdr.entity_type) {
        case MODEL_ENTITY_LOOP_PROP:
            spawned = Render_PtrAsActorNode(LoopProp_Spawn(obj, points, (s16)obj->point_count));
            break;
        case MODEL_ENTITY_MOVER_00:
            mover_mode = 0x0;
            break;
        case MODEL_ENTITY_MOVER_01:
            mover_mode = 0x1;
            break;
        case MODEL_ENTITY_MOVER_02:
            mover_mode = 0x2;
            break;
        case MODEL_ENTITY_MOVER_03:
            mover_mode = 0x3;
            break;
        case MODEL_ENTITY_MOVER_FLAG_A:
            mover_mode = ((obj->param_2e & 0x8000U) != 0U) ? 0x10 : 0x4;
            break;
        case MODEL_ENTITY_MOVER_FLAG_B:
            mover_mode = ((obj->param_2e & 0x8000U) != 0U) ? 0x11 : 0x5;
            break;
        case MODEL_ENTITY_MOVER_06:
            mover_mode = 0x6;
            break;
        case MODEL_ENTITY_MOVER_07:
            mover_mode = 0x7;
            break;
        case MODEL_ENTITY_MOVER_09:
            mover_mode = 0x9;
            break;
        case MODEL_ENTITY_MOVER_0A:
        case MODEL_ENTITY_MOVER_0A_1:
        case MODEL_ENTITY_MOVER_0A_2:
        case MODEL_ENTITY_MOVER_0A_3:
        case MODEL_ENTITY_MOVER_0A_4:
        case MODEL_ENTITY_MOVER_0A_5:
            mover_mode = 0xA;
            break;
        case MODEL_ENTITY_MOVER_0B:
        case MODEL_ENTITY_MOVER_0B_1:
        case MODEL_ENTITY_MOVER_0B_2:
        case MODEL_ENTITY_MOVER_0B_3:
        case MODEL_ENTITY_MOVER_0B_4:
        case MODEL_ENTITY_MOVER_0B_5:
            mover_mode = 0xB;
            break;
        case MODEL_ENTITY_MOVER_0C:
            mover_mode = 0xC;
            break;
        case MODEL_ENTITY_MOVER_0D:
            mover_mode = 0xD;
            break;
        case MODEL_ENTITY_MOVER_0E:
            mover_mode = 0xE;
            break;
        case MODEL_ENTITY_MOVER_0F:
            mover_mode = 0xF;
            break;
        case MODEL_ENTITY_MOVER_12:
            mover_mode = 0x12;
            break;
        case MODEL_ENTITY_MOVER_13:
            mover_mode = 0x13;
            break;
        case MODEL_ENTITY_MOVER_14_A:
        case MODEL_ENTITY_MOVER_14_B:
        case MODEL_ENTITY_MOVER_14_C:
        case MODEL_ENTITY_MOVER_14_D:
            mover_mode = 0x14;
            break;

        case MODEL_ENTITY_DRONE:
            spawned = Render_PtrAsActorNode(Drone_Spawn(&pos, &rot, obj, points, (s32)obj->point_count));
            break;
        case MODEL_ENTITY_MISSILE_SALVO:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Ovl11_Mission_SpawnMissileSalvo(obj, points, (s16)obj->point_count));
            }
            break;
        case MODEL_ENTITY_HOMING_PROJ:
            spawned = Render_PtrAsActorNode(Projectile_SpawnHoming((s32)(uintptr_t)(&pos), &rot, obj));
            break;
        case MODEL_ENTITY_TRACK_START:
            Ovl12_Mission_SetTrackSegmentStart((s32)obj->param_2c, (s32)(uintptr_t)(points), (s16)obj->point_count);
            break;
        case MODEL_ENTITY_TRACK_END:
            Ovl12_Mission_SetTrackSegmentEnd((s32)obj->param_2c, (s32)(uintptr_t)(points), (s16)obj->point_count);
            break;
        case MODEL_ENTITY_GUNSHIP:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Render_S32AsPtr(Ovl11_Mission_SpawnGunship(obj, points, (s16)obj->point_count)));
            }
            break;
        case MODEL_ENTITY_ANIM_PROP_35:
            spawned = Render_PtrAsActorNode(AnimProp_Spawn(&pos.x, &rot, obj, 0x35));
            break;
        case MODEL_ENTITY_ANIM_PROP_36:
            spawned = Render_PtrAsActorNode(AnimProp_Spawn(&pos.x, &rot, obj, 0x36));
            break;
        case MODEL_ENTITY_BARREL_40:
            spawned = Render_PtrAsActorNode(ExplosiveBarrel_Spawn(&pos.x, obj, 0x40));
            break;
        case MODEL_ENTITY_BARREL_51:
            spawned = Render_PtrAsActorNode(ExplosiveBarrel_Spawn(&pos.x, obj, 0x51));
            break;

        case MODEL_ENTITY_PLAYER_SPAWN_1:
        case MODEL_ENTITY_PLAYER_SPAWN_2:
        case MODEL_ENTITY_PLAYER_SPAWN_4:
        case MODEL_ENTITY_PLAYER_SPAWN_7: {
            s32 spawn_flag = 0;
            if (rom_hdr.entity_type == MODEL_ENTITY_PLAYER_SPAWN_7) {
                spawn_flag = 7;
            } else if (rom_hdr.entity_type == MODEL_ENTITY_PLAYER_SPAWN_1) {
                spawn_flag = 1;
            } else if (rom_hdr.entity_type == MODEL_ENTITY_PLAYER_SPAWN_2) {
                spawn_flag = 2;
            } else if (rom_hdr.entity_type == MODEL_ENTITY_PLAYER_SPAWN_4) {
                spawn_flag = 4;
            }
            spawned = Render_PtrAsActorNode(MovingProp_Spawn(&pos.x, &rot, &bank_entries[obj->object_id], spawn_flag, (s32)obj->variant_a, (u8)obj->param_30));
            break;
        }

        case MODEL_ENTITY_GUARD_OR_TURRET_A:
        case MODEL_ENTITY_GUARD_OR_TURRET_B:
            if (skip_spawns == 0) {
                switch ((GuardSpawnPresetKind)obj->param_34) {
                case GUARD_PRESET_TURRET_A:
                case GUARD_PRESET_TURRET_B:
                case GUARD_PRESET_TURRET_C:
                case GUARD_PRESET_TURRET_D:
                case GUARD_PRESET_TURRET_E:
                case GUARD_PRESET_TURRET_F:
                    spawned = Render_PtrAsActorNode(Turret_Spawn(
                        &pos.x,
                        &rot,
                        (s32)(uintptr_t)(points),
                        (s32)obj->variant_b,
                        (s32)obj->param_2c,
                        (s32)obj->param_2e,
                        (s32)obj->param_30,
                        (s32)obj->param_32,
                        obj->param_34,
                        obj->param_36,
                        (s32)obj->param_38,
                        (s32)obj->param_3a,
                        0,
                        (u8)(obj->param_40 & 0xFFU),
                        (s32)obj->param_42));
                    break;
                default:
                    if (obj->param_34 < GUARD_PRESET_MAX) {
                        spawned = Render_PtrAsActorNode(GuardAI_SpawnGuard(
                            &pos.x,
                            &rot,
                            points,
                            0,
                            (s32)obj->variant_b,
                            (s32)obj->param_2c,
                            (s32)obj->param_2e,
                            (s32)obj->param_30,
                            (s32)obj->param_32,
                            (s32)obj->param_34,
                            (s32)obj->param_36,
                            (s32)obj->param_38,
                            (s32)obj->param_3a,
                            0,
                            (s32)(obj->param_40 & 0xFFU),
                            (s32)obj->param_42));
                    }
                    break;
                }
            }
            break;

        case MODEL_ENTITY_GUARD_PRESET:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(GuardAI_SpawnGuard(
                    &pos.x,
                    &rot,
                    points,
                    0,
                    (s32)obj->variant_b,
                    (s32)obj->param_2c,
                    (s32)obj->param_2e,
                    (s32)obj->param_30,
                    (s32)obj->param_32,
                    (s32)obj->param_34,
                    (s32)obj->param_36,
                    (s32)obj->param_38,
                    (s32)obj->param_3a,
                    2,
                    (s32)(obj->param_40 & 0xFFU),
                    (s32)obj->param_42));
            }
            break;

        case MODEL_ENTITY_SECURITY_CAM:
            spawned = Render_PtrAsActorNode(SecurityCam_Spawn(&pos.x, &rot, (s32)(uintptr_t)(points), (s32)obj->variant_b, (u8)(obj->param_2c & 0xFFU), (u8)(obj->param_2e & 0xFFU), (s32)obj->variant_a));
            break;
        case MODEL_ENTITY_DESTRUCTIBLE_2E:
        case MODEL_ENTITY_DESTRUCTIBLE_8F:
            spawned = Render_PtrAsActorNode(Destructible_Spawn(&pos.x, &rot, &bank_entries[obj->object_id], obj));
            break;
        case MODEL_ENTITY_SWITCH_2D:
        case MODEL_ENTITY_SWITCH_2F:
        case MODEL_ENTITY_SWITCH_8E:
        case MODEL_ENTITY_SWITCH_90:
            spawned = Render_PtrAsActorNode(SwitchProp_Spawn(&pos.x, &rot, obj, points));
            break;
        case MODEL_ENTITY_TRIGGER_ZONE:
            spawned = Render_PtrAsActorNode(TriggerZone_Spawn(&pos.x, &rot, &bank_entries[obj->object_id], (s8)(obj->param_2c & 0xFFU)));
            break;

        case MODEL_ENTITY_PLAYER_SPAWN_MAIN:
            if (skip_spawns == 0) {
                if (gStageMenu_BootConfig != 0) {
                    if ((gStage_ProfileDifficultyState[0] == 2U) || (gStage_ProfileDifficultyState[0] == 3U)) {
                        if (obj->param_2e != 0U) {
                            Player_RegisterSpawnPoint(&pos, &rot, (s8)obj->param_2c);
                        }
                    } else if (obj->param_2e == 0U) {
                        Player_RegisterSpawnPoint(&pos, &rot, (s8)obj->param_2c);
                    }
                } else {
                    Player_Init(NULL, &pos, &rot, (s32)(uintptr_t)(obj));
                }
            }
            break;

        case MODEL_ENTITY_MP_SPAWN_A:
        case MODEL_ENTITY_MP_SPAWN_B:
        case MODEL_ENTITY_MP_SPAWN_C:
        case MODEL_ENTITY_MP_SPAWN_D:
            if (skip_spawns == 0) {
                if (gStageMenu_BootConfig != 0) {
                    if ((gStage_ProfileDifficultyState[0] == 2U) || (gStage_ProfileDifficultyState[0] == 3U)) {
                        if (obj->param_2e != 0U) {
                            Player_RegisterSpawnPoint(&pos, &rot, (s8)obj->param_2c);
                        }
                    } else if (obj->param_2e == 0U) {
                        Player_RegisterSpawnPoint(&pos, &rot, (s8)obj->param_2c);
                    }
                } else {
                    Player_RegisterSpawnPoint(&pos, &rot, (s8)obj->param_2c);
                }
            }
            break;

        case MODEL_ENTITY_TRIGGER_4B:
        case MODEL_ENTITY_TRIGGER_4C:
            spawned = Render_PtrAsActorNode(StageActor_SpawnTriggerZone((s32)(uintptr_t)(&pos), &rot, &bank_entries[obj->object_id], obj));
            break;
        case MODEL_ENTITY_CAMERA_PROP:
            spawned = Render_PtrAsActorNode(Camera_SpawnPropActor((s32)(uintptr_t)(&pos), &rot, obj));
            break;
        case MODEL_ENTITY_PICKUP_EX:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Pickup_SpawnItemEx(
                    &pos.x,
                    &rot,
                    obj->object_id,
                    (s32)bank_idx,
                    obj->param_2c,
                    obj->param_2e,
                    obj->param_30,
                    obj->param_32,
                    obj->param_34,
                    obj->param_36,
                    (s32)obj->param_42,
                    obj->param_38,
                    (s32)(uintptr_t)(points),
                    (u8)obj->point_count));
            }
            break;
        case MODEL_ENTITY_MINE_5A:
        case MODEL_ENTITY_MINE_7E:
            Mine_SpawnProjectile(
                &pos.x,
                &rot,
                Render_PtrAsF32(obj),
                Render_S32AsPtr((s32)bank_idx),
                obj->param_2c,
                obj->param_2e,
                obj->param_30,
                obj->param_32,
                (s32)obj->param_34,
                (s32)obj->param_36,
                (s32)obj->param_38,
                (s32)obj->param_3a,
                (s32)obj->param_40,
                (s32)obj->param_42);
            break;
        case MODEL_ENTITY_CHASE_VEHICLE:
            spawned = Render_PtrAsActorNode(Ovl12_Mission_SpawnChaseVehicle((s32)rom_hdr.entity_type, &pos, &rot, (s32)(uintptr_t)(obj), (s32)obj->point_count));
            break;
        case MODEL_ENTITY_LASER_EMITTER:
            spawned = Render_PtrAsActorNode(Ovl03_Mission_SpawnLaserEmitter(&pos, &rot, (s32)(uintptr_t)(points), (s16)obj->point_count));
            break;

        case MODEL_ENTITY_LIGHT_MARKER_4D:
        case MODEL_ENTITY_LIGHT_MARKER_4E: {
            RenderVisualComponent *room = Render_PtrAsVisual(Render_S32AsPtr(WorldRoom_UpdateActorRoomMembership(Render_PtrAsVoidPtrSlot(&gAi_WorldRootPtr), &pos.x)));
            if (room != NULL) {
                RenderLightMarker *marker = (RenderLightMarker *)Render_AllocTaggedPtr(0x2C, 0x10);
                Vec3f dir = *Render_GetDefaultMarkerDir();
                Vec3s angles_s16;
                RenderMatrix3x3f mtx;

                marker->next = room->ext->light_markers;
                room->ext->light_markers = marker;
                marker->marker_type = (u8)obj->param_32;
                marker->pos = pos;
                marker->end_pos = pos;
                angles_s16.x = (s16)(s32)rot.x;
                angles_s16.y = (s16)(s32)rot.y;
                angles_s16.z = (s16)(s32)rot.z;
                Math_Matrix3x3FromEulerZYX(&angles_s16, &mtx);
                Math_Matrix3x3TransformVec3InPlace(&mtx, &dir);
                marker->color_scale.x = dir.x * 255.0f;
                marker->color_scale.y = dir.y * 255.0f;
                marker->color_scale.z = dir.z * 255.0f;
                marker->end_pos.x += dir.x * 20.0f;
                marker->end_pos.y += dir.y * 20.0f;
                marker->end_pos.z += dir.z * 20.0f;
                if ((obj->param_2c == 0U) && (obj->param_30 == 0U)) {
                    marker->color_r = 0xFFU;
                    marker->color_g = 0xFFU;
                    marker->color_b = 0xFFU;
                } else {
                    marker->color_r = (u8)obj->param_2c;
                    marker->color_g = (u8)obj->param_2e;
                    marker->color_b = (u8)obj->param_30;
                }
            }
            break;
        }

        case MODEL_ENTITY_COUNTDOWN_A:
        case MODEL_ENTITY_COUNTDOWN_B:
            Mission_SpawnCountdownTimer(obj, (s8)(((s32)rom_hdr.entity_type + 0x6F) & 0xFF));
            break;
        case MODEL_ENTITY_COUNTDOWN_C:
        case MODEL_ENTITY_COUNTDOWN_D:
            Mission_SpawnCountdownTimer(obj, (s8)(((s32)rom_hdr.entity_type + 0x6D) & 0xFF));
            break;

        case MODEL_ENTITY_TIMER_COLORS: {
            u8 *fog_bytes = Render_GetFogColorBytes();
            fog_bytes[0] = (u8)obj->param_2c;
            fog_bytes[1] = (u8)obj->param_2e;
            fog_bytes[2] = (u8)obj->param_30;
            fog_bytes[3] = (u8)obj->param_32;
            fog_bytes[4] = (u8)obj->param_34;
            fog_bytes[5] = (u8)obj->param_36;
            fog_bytes[6] = (u8)obj->param_38;
            fog_bytes[7] = (u8)obj->param_3a;
            fog_bytes[8] = (u8)obj->flags_3c;
            break;
        }

        case MODEL_ENTITY_FOG_SKY_29:
        case MODEL_ENTITY_FOG_SKY_2A: {
            u8 *sky_bytes = Render_GetSkyColorBytes();
            f32 *fog_fov = Render_GetStageFogFovPtr();
            sky_bytes[0] = (u8)obj->param_2c;
            sky_bytes[1] = (u8)obj->param_2e;
            sky_bytes[2] = (u8)obj->param_30;
            sky_bytes[3] = (u8)obj->param_32;
            sky_bytes[4] = (u8)obj->param_34;
            gMission_UpdateCountdownTimer_Ptr = 0;
            sky_bytes[5] = (u8)obj->param_36;
            gCombat_TraceSurfaceImpact_Ptr = (u8)obj->flags_3c;
            if (gCombat_TraceSurfaceImpact_Ptr == 0U) {
                gCombat_TraceSurfaceImpact_Ptr = 0xFFU;
            }
            if (obj->param_38 != 0U) {
                gBoot_InitCoreSubsystems_Block_4 = 0.017453292f / (f32)obj->param_38;
            } else {
                gBoot_InitCoreSubsystems_Block_4 = 0.0f;
            }
            if (obj->param_3a != 0U) {
                *fog_fov = (f32)obj->param_3a;
                Camera_SetAllFieldOfView(60.0f);
            }
            gStage_ActiveHeadConfig = (u32)((*fog_fov * 0.003921569f) * (f32)sky_bytes[1]);
            if (rom_hdr.entity_type == MODEL_ENTITY_FOG_SKY_29) {
                gCamera_ForegroundPrimaryMesh = ModelAsset_GetEntry((s32)obj->object_id, (s32)bank_idx);
            }
            break;
        }

        case MODEL_ENTITY_MODEL_ENTRY_2B:
        case MODEL_ENTITY_MODEL_ENTRY_79:
        case MODEL_ENTITY_MODEL_ENTRY_7A:
            if (obj->param_38 != 0U) {
                gMission_AdvanceFrameCounters_Value = 0.017453292f / (f32)obj->param_38;
            } else {
                gMission_AdvanceFrameCounters_Value = 0.0f;
            }
            gCamera_ForegroundSecondaryMesh = ModelAsset_GetEntry((s32)obj->object_id, (s32)bank_idx);
            break;

        case MODEL_ENTITY_STAGE_MENU:
            StageMenu_InitSession(0U);
            break;
        case MODEL_ENTITY_MP_FLAG:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Ovl01_Multiplayer_SpawnFlagItem(&pos, &rot, (s32)obj->param_2c));
            }
            break;
        case MODEL_ENTITY_MP_CRATE:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Ovl01_Multiplayer_SpawnObjectiveCrate(&pos, &rot, (s32)obj->param_2c));
            }
            break;
        case MODEL_ENTITY_MP_TEAM_BASE:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Ovl01_Multiplayer_SpawnTeamBase(&pos, &rot, (s16)obj->param_2c));
            }
            break;
        case MODEL_ENTITY_MP_UPLINK:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Ovl01_Multiplayer_SpawnUplinkTerminal(&pos, &rot, (s16)obj->param_2c));
            }
            break;
        case MODEL_ENTITY_VFX_EMITTER:
            Vfx_SpawnEmitter(&pos.x, (s32)obj->param_2c, (s32)(uintptr_t)(points), (s16)obj->point_count);
            break;
        case MODEL_ENTITY_VFX_DUST:
            Vfx_SpawnDustCloud(&pos.x, obj);
            break;
        case MODEL_ENTITY_BREAKABLE_GLASS:
            Vfx_SpawnBreakableGlass(&pos.x, obj, (s32)(uintptr_t)(points), (s16)obj->point_count);
            break;
        case MODEL_ENTITY_VFX_PARTICLE_47:
        case MODEL_ENTITY_VFX_PARTICLE_48:
        case MODEL_ENTITY_VFX_PARTICLE_49: {
            s16 fx_type = 0x47;
            if (rom_hdr.entity_type == MODEL_ENTITY_VFX_PARTICLE_48) {
                fx_type = 0x48;
            } else if (rom_hdr.entity_type == MODEL_ENTITY_VFX_PARTICLE_49) {
                fx_type = 0x49;
            }
            Vfx_SpawnParticleEx(
                fx_type,
                &pos.x,
                &rot,
                (s32)obj->param_2c,
                obj->param_2e,
                obj->param_30,
                (u8)obj->param_32,
                (s32)(uintptr_t)(points),
                obj->point_count);
            break;
        }
        case MODEL_ENTITY_VFX_STEAM:
            Vfx_SpawnSteamVent(&pos.x, (s32)(obj->param_2c & 0xFFU));
            break;
        case MODEL_ENTITY_TARGET_PROP:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(TargetProp_Spawn(&pos.x, &rot, obj));
            }
            break;
        case MODEL_ENTITY_DOOR_PANEL:
            spawned = Render_PtrAsActorNode(Vfx_SpawnDoorOrPanel(&pos.x, &rot, obj));
            break;
        case MODEL_ENTITY_WATER_SPLASH:
            spawned = Render_PtrAsActorNode(Vfx_SpawnWaterSplash(&pos.x, &rot, obj));
            break;
        case MODEL_ENTITY_PICKUP_SIMPLE:
            spawned = Render_PtrAsActorNode(Pickup_SpawnItem((s32)(uintptr_t)(&pos), (s32)(uintptr_t)(&rot), obj));
            break;
        case MODEL_ENTITY_REACTOR_TIMER:
            spawned = Render_PtrAsActorNode(Ovl14_Mission_SpawnReactorTimer((s32)(uintptr_t)(&pos), &rot, obj));
            break;
        case MODEL_ENTITY_ESCAPE_SUB:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Ovl14_Mission_SpawnEscapeSubmarine((s32)(uintptr_t)(&pos), &rot, obj));
            }
            break;
        case MODEL_ENTITY_VALVE_CTRL:
            if (skip_spawns == 0) {
                spawned = Render_PtrAsActorNode(Ovl13_Mission_SpawnValveController(obj, points, (s16)obj->point_count));
            }
            break;
        case MODEL_ENTITY_HUD_PROMPT:
            spawned = Render_PtrAsActorNode(Hud_SpawnMissionPrompt(&pos.x, &rot, obj));
            break;
        case MODEL_ENTITY_FIRE_HAZARD:
            Vfx_SpawnFireHazard(&pos.x, (s32)obj->param_2c);
            break;
        default:
            break;
        }

        if (mover_mode >= 0) {
            spawned = Render_PtrAsActorNode(Platform_SpawnMoverActor(
                mover_mode,
                (s32)(uintptr_t)(&pos),
                &rot,
                obj,
                points,
                (s32)obj->variant_a,
                obj->variant_b));
        }

        if (spawned != NULL) {
            s32 apply_flags = 1;
            if ((rom_hdr.entity_type >= 0xDU) && (rom_hdr.entity_type < 0x12U)) {
                apply_flags = 0;
            } else if ((rom_hdr.entity_type >= 0x23U) && (rom_hdr.entity_type < 0x27U)) {
                apply_flags = 0;
            }

            if (apply_flags != 0) {
                if ((obj->flags_3c & 1U) != 0U) {
                    spawned->base.motion_flags &= ~0x400U;
                }
                if ((obj->flags_3c & 0x40000U) != 0U) {
                    spawned->base.motion_flags &= ~0x200U;
                }
                if ((obj->flags_3c & 0x100000U) != 0U) {
                    spawned->base.motion_flags |= 0x20000000U;
                }
                if ((obj->flags_3c & 2U) != 0U) {
                    spawned->base.motion_flags |= 0x800U;
                }
                if ((obj->flags_3c & 0x80U) != 0U) {
                    spawned->base.motion_flags |= 2U;
                }
                if ((obj->flags_3c & 0x10U) != 0U) {
                    spawned->base.motion_flags |= 4U;
                }
                if ((obj->flags_3c & 0x20U) != 0U) {
                    spawned->base.motion_flags |= 8U;
                }
                if ((obj->flags_3c & 0x100U) != 0U) {
                    spawned->base.motion_flags |= 1U;
                }
                if ((obj->flags_3c & 0x40U) != 0U) {
                    spawned->base.motion_flags |= 0x10U;
                }
                if ((obj->flags_3c & 8U) != 0U) {
                    spawned->base.motion_flags |= 0x20U;
                }
                if ((obj->flags_3c & 0x200U) != 0U) {
                    spawned->base.motion_flags |= 0x40U;
                }
                if ((obj->flags_3c & 0x400U) != 0U) {
                    spawned->base.motion_flags |= 0x80U;
                }
                if ((obj->flags_3c & 0x4000U) != 0U) {
                    spawned->base.motion_flags |= 0x100000U;
                }
                if ((obj->flags_3c & 0x8000U) != 0U) {
                    spawned->base.motion_flags |= 0x200000U;
                }
                if ((obj->flags_3c & 4U) != 0U) {
                    spawned->extra_byte_7e = 0xCU;
                }
                if ((obj->flags_3c & 0x80000U) != 0U) {
                    spawned->base.motion_flags |= 0x800000U;
                }
                spawned->max_dist = 0.0f;
                if ((obj->flags_3c & 0x10000U) != 0U) {
                    spawned->max_dist = 5.0f;
                }
                if ((obj->flags_3c & 0x20000U) != 0U) {
                    spawned->max_dist += 10.0f;
                }
            }
        }

        obj++;
        remaining--;
    }

    if (gStageMenu_BootConfig != 0) {
        s32 i;
        Vec3f *spawn_pos = Render_GetPlayerSpawnPosList();
        Vec3f *spawn_rot = Render_GetPlayerSpawnRotList();
        void **player_list = Render_GetPlayerActorList();
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            Player_Init(Render_S32AsPtr((s32)(s16)i), &spawn_pos[i], &spawn_rot[i], (s32)(uintptr_t)(obj));
        }
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            Player_SelectSpawnPoint(player_list[i]);
        }
    }

    Memory_FreeTagged(placements_base, 0x2D);

    if ((skip_spawns == 0) && (stage_hdr->rom_radar_offset != 0U)) {
        RenderRadarPoint *radar_pts = Render_PtrAsRadarList(Render_AllocTaggedPtr((s32)(stage_hdr->radar_count * 0x1CU), 0x2D));
        u32 r;
        Dma_RomReadAligned((s32)(uintptr_t)(radar_pts), Render_GetEngineRomOffset(stage_hdr->rom_radar_offset), stage_hdr->radar_count * 0x1CU);
        for (r = 0; r < stage_hdr->radar_count; r++) {
            Hud_AddEnemyRadarBlip((s32)(uintptr_t)(&radar_pts[r]), &radar_pts[r]);
        }
        Memory_FreeTagged(radar_pts, 0x2D);
    }

    Memory_SetStackTop(stack_top);
}

void LevelLoader_ResetEngineState(void) {
    void **boot_slots = Render_GetBootStateSlots();
    s32 *spawn_ids = Render_GetPlayerSpawnIds();
    RenderTrackSlotRecord *tracks_a = Render_GetTrackSlotsA();
    RenderTrackSlotRecord *tracks_b = Render_GetTrackSlotsB();
    u32 i;

    Memory_BeginDynamicHeap(0);
    Memory_ResetPoolCounters();
    Render_ConfigurePoolLimits();
    Player_ResetSpawnPoints();
    Mission_ResetTimerDigits();

    for (i = 0; i < 6U; i++) {
        boot_slots[i] = NULL;
    }
    for (i = 0; i < 4U; i++) {
        spawn_ids[i] = 0;
    }
    for (i = 0; i < 6U; i++) {
        u32 j;
        for (j = 0; j < 6U; j++) {
            tracks_b[i].fields[j] = 0;
            tracks_a[i].fields[j] = 0;
        }
    }

    gHud_QueueTextMessage_Counter = 0;
    Render_SetScratchWorldRoot(Render_PtrAsWorldRoot(Render_AllocScratchRootPtr()));
    Hud_DrawRadarAndMarkers();
    gModelRender_DrawActor_State_5 = (s8)0xA0;
    gModelRender_DrawActor_State_12 = 0x60;
    gModelRender_DrawActor_Buffer_2[0] = 0xEFU;
    gModelRender_DrawActor_Buffer_1[0] = 0x40U;
    gCamera_UpdateScreenFlash_Buffer_21[0] = 0x10U;
    gCamera_VisibleRoomHead = 0;
    gCamera_UpdateScreenFlash_Buffer_17[0] = 0xFFU;
    gCamera_UpdateScreenFlash_Buffer_18[0] = 0xFFU;
    gCamera_UpdateScreenFlash_Buffer_16[0] = 0xFFU;
    gLevelLoader_ResetEngineState_State_3 = (s8)0xFF;
    gLevelLoader_ResetEngineState_State_2 = (s8)0xFF;
    gLevelLoader_ResetEngineState_State_1 = (s8)0xFF;
    gModelRender_DrawActor_State_4 = 0;
    gModelRender_DrawActor_State_3 = 0;
    gModelRender_DrawActor_State_10 = 0;
    gModelRender_DrawActor_State_6 = 0;
    gModelRender_DrawActor_Buffer_3[0] = 8U;
    gCamera_UpdateScreenFlash_Buffer_20[0] = 0U;
    gCamera_UpdateScreenFlash_Buffer_23[0] = 8U;
    gModelRender_DrawActor_State_8 = 0;
    gModelRender_DrawActor_State_9 = (s8)0xFF;
    gModelRender_DrawActor_State_2 = 0;
    gRender_EmitActorEnvColor_Buffer_1[0] = 0U;
    gRender_EmitActorEnvColor_Buffer_3[0] = 0xFFU;
    gRender_EmitActorEnvColor_Buffer_2[0] = 0U;
    gModelRender_DrawActor_State_11 = 0;
    gModelRender_DrawActor_State_1 = 0;
    gModelRender_DrawActor_State_7 = (s8)0x80;
    gCamera_UpdateScreenFlash_Buffer_19[0] = 0U;
    gCamera_UpdateScreenFlash_Buffer_1[0] = 0U;
    gCamera_UpdateScreenFlash_Buffer_22[0] = 0x80U;
    gOvl15_TickStage_Buffer_1[0] = 0U;
    gOvl15_TickStage_Buffer_4[0] = 0U;
    gPlayer_GlobalSwitchRenderFlag[0] = 0U;
    gGuardAI_SpawnGuard_Flag = 0;
    gHud_CreatePauseBanner_Buffer[0] = 0;
    gOvl07_TickStage_Buffer_2[0] = 0U;
    gFrontend_SetupBackdropModel_Buffer[0] = 0U;
    gModelAsset_LoadModelRange_Buffer[0] = 0U;
    gAi_CrushDoorActor = 0;
}

void LevelLoader_SetStageAndReset(s32 stage_id) {
    gAi_ApplyCollisionStep_State = stage_id;
    LevelLoader_ResetEngineState();
}

void LevelLoader_SelectOverlayBank(s32 stage_id) {
    s16 *table = Render_GetOverlayStageIdTable();
    u16 idx = 0U;

    gAi_ApplyCollisionStep_State = stage_id;
    gGuardAI_UpdateAwareness_State = 0U;

    for (idx = 0U; idx < 0x20U; idx++) {
        if ((s32)table[idx] == stage_id) {
            gGuardAI_UpdateAwareness_State = idx;
            return;
        }
    }
}

void LevelLoader_LoadOverlaySegment(s32 stage_id) {
    if (gGuardAI_UpdateAwareness_State != 0U) {
        RenderOverlayRomSlot *slot = Render_GetOverlayRomSlot((s32)gGuardAI_UpdateAwareness_State);
        if (slot->bss_start != 0U) {
            Dma_RomReadSync(Render_GetOverlayLoadBase(), slot->rom_start, (u32)(slot->rom_end - slot->rom_start));
            memset(Render_U32AsPtr(slot->bss_start), 0, slot->bss_end - slot->bss_start);
        }
        if (stage_id == 0x19) {
            Ovl12_Mission_AllocTrackTables();
        }
        if (gStageMenu_BootConfig != 0) {
            gActor_UpdateAll_Buffer[0] = 1;
            Ovl01_Multiplayer_ResetHudElementSlots();
        } else {
            gActor_UpdateAll_Buffer[0] = 0;
        }
    }
}

void LevelLoader_BeginStageLoad(s32 stage_id) {
    LevelLoader_SelectOverlayBank(stage_id);
    StageMenu_ResetGlobalState(0U);
    AnimBank_ResetAllSlots();
    Render_GetScratchWorldRoot()->stage_id = stage_id;
    LevelLoader_LoadOverlaySegment(stage_id);
    if (stage_id != 0xF) {
        ModelAsset_PreloadBankList(Render_GetSharedBankListPtr());
    }
}

void LevelLoader_PreloadStageAssets(s32 stage_id) {
    s16 bank_list[256];
    s16 *extra_list = NULL;
    s32 i;

    bank_list[0] = -1;
    ModelAsset_LoadBankHeader(stage_id);
    ModelAsset_LoadModelRange(Render_GetBootWorldRootS32(), (s16)stage_id, 1U);

    switch ((StageAssetPreloadId)stage_id) {
    case STAGE_ID_02:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_2);
        break;
    case STAGE_ID_14:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_3);
        break;
    case STAGE_ID_10:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_4);
        break;
    case STAGE_ID_22:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_5);
        break;
    case STAGE_ID_19:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_6);
        break;
    case STAGE_ID_26:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_7);
        break;
    case STAGE_ID_01:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_8);
        break;
    case STAGE_ID_0B:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_9);
        break;
    case STAGE_ID_29:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_10);
        break;
    case STAGE_ID_28:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_11);
        break;
    case STAGE_ID_1C:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_12);
        break;
    case STAGE_ID_12:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_13);
        break;
    case STAGE_ID_1D:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_14);
        break;
    case STAGE_ID_21:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_15);
        break;
    case STAGE_ID_24:
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_1);
        break;
    case STAGE_ID_00:
    case STAGE_ID_04:
    case STAGE_ID_07:
    case STAGE_ID_09:
    case STAGE_ID_0C:
    case STAGE_ID_13:
    case STAGE_ID_15:
    case STAGE_ID_16:
    case STAGE_ID_17:
    case STAGE_ID_18:
    case STAGE_ID_1A:
    case STAGE_ID_1F:
    case STAGE_ID_20:
    case STAGE_ID_27: {
        s16 bank_val = 0x1FA;
        for (i = 0x1B; i >= 0; i--) {
            bank_list[i] = bank_val;
            bank_val--;
        }
        bank_list[0x1C] = -1;
        ModelAsset_PreloadBankList(bank_list);
        extra_list = Render_GetRomBankList(&gLevelLoader_PreloadStageAssets_RomBlock_16);
        break;
    }
    default:
        extra_list = NULL;
        break;
    }

    if (extra_list != NULL) {
        ModelAsset_PreloadBankList(extra_list);
    }

    if (gPlayer_InitDefaultWeapons_Buffer[0] != 0U) {
        s16 bank_val = 0x1FA;
        for (i = 0x1B; i >= 0; i--) {
            bank_list[i] = bank_val;
            bank_val--;
        }
        bank_list[0x1C] = -1;
        ModelAsset_PreloadBankList(bank_list);
    }

    if (gPlayer_Init_Flag != 0) {
        for (i = 0; i < 0x1E; i++) {
            bank_list[i] = Render_GetBankTableEntry(i)->bank_id;
        }
        bank_list[0x1E] = -1;
        ModelAsset_PreloadBankList(&bank_list[1]);
    }

    if (gStageMenu_BootConfig != 0) {
        ModelAsset_PreloadBankList(Render_GetCoreBankListPtr());
    }
}

void LevelLoader_FinalizeWorldLink(void) {
    WorldRoom_LinkPortals(Render_GetBootWorldRoomList());
    Actor_DestroyAll();
    Particle_InitPool();
    OverlayPool_Init();
    Pool_ClearEntitySlots();
    Anim_InitSystem();
    WorldRoom_CollectVisibleNeighbors(Render_GetBootWorldRoomList());
    Memory_BeginDynamicHeap(1);
}

void LevelLoader_ActivateWorld(void) {
    Actor_UnloadAllModels();
}

void LevelLoader_LoadStage(s32 stage_id) {
    LevelLoader_SetStageAndReset(stage_id);
    LevelLoader_BeginStageLoad(stage_id);
    LevelLoader_PreloadStageAssets(stage_id);
    LevelLoader_FinalizeWorldLink();
    LevelLoader_LoadStageGeometry(Render_GetBootWorldRootS32(), (s16)stage_id);
    LevelLoader_ActivateWorld();
    if (gStageMenu_BootConfig != 0) {
        Ovl01_Multiplayer_BuildRadarOverlay();
    }
}

void LevelLoader_BootFrontEnd(void) {
    Video_ResetDisplayAndBuffers();
    LevelLoader_ResetEngineState();
    MissionState_InitLevel(0x24, 0);
    LevelLoader_LoadStage(0x24);
    Mission_LoadBriefingStrings();
}

void LevelLoader_RequestStageTransition(s8 stage_id) {
    Rumble_StopAll();
    gGame_MainLoopTick_Buffer_4[0] = stage_id;
    gGame_MainLoopTick_Flag = 1;
    gStageMenu_HiResModeWords = 0;
    gActor_UpdateAll_Buffer[0] = 0;
}
