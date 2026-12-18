/* Modular unit ai/player_gadgets_core: Player_SpawnHudWeaponModel, Player_BeginWeaponSwitch, Player_SetEquipTransitionState and helpers. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

static void Ai_BuildCameraBasisMatrix(f32 yaw_bin, f32 pitch_bin, f32 *mat);
static void Ai_ExecuteWeaponShot(AiActor *actor, AiPlayerData *player_data, AiWeaponDef *weapon, s32 player_idx);
static s32 Ai_IsDualWieldOrTurret(AiActor *actor, AiWeaponDef *weapon);
static void Ai_SpawnProjectileBurst(s32 player_idx, AiActor *actor, AiWeaponDef *weapon, Vec3f *muzzle_pos, Vec3f *angles, Vec3f *dir, s32 target_actor);

void Ai_StopVoiceIfActive(AiPlayerData *player_data) {
    if (player_data->active_voice_handle != -1) {
        Sfx_StopVoiceAndUnregister(player_data->active_voice_handle);
        player_data->active_voice_handle = -1;
    }
}

static void Ai_BuildCameraBasisMatrix(f32 yaw_bin, f32 pitch_bin, f32 *mat) {
    f32 sin_pitch = Math_SinBinaryAngle(pitch_bin);
    f32 cos_pitch = Math_CosBinaryAngle(pitch_bin);
    f32 sin_yaw = Math_SinBinaryAngle(yaw_bin);
    f32 cos_yaw = Math_CosBinaryAngle(yaw_bin);

    mat[0] = sin_pitch;
    mat[1] = -(cos_yaw * cos_pitch);
    mat[2] = cos_pitch * sin_yaw;
    mat[3] = 0.0f;
    mat[4] = sin_yaw;
    mat[5] = cos_yaw;
    mat[6] = -cos_pitch;
    mat[7] = -(sin_pitch * cos_yaw);
    mat[8] = sin_yaw * sin_pitch;
}

static void Ai_SpawnProjectileBurst(s32 player_idx, AiActor *actor, AiWeaponDef *weapon, Vec3f *muzzle_pos, Vec3f *angles, Vec3f *dir, s32 target_actor) {
    u32 pellet_idx;
    void *proj;

    if ((weapon->projectile_flags & 0x201U) == 1U) {
        gMenu_MissionStats += 1;
    }
    for (pellet_idx = 0; pellet_idx < weapon->pellets_per_shot; pellet_idx++) {
        proj = Projectile_SpawnAndFire((s16)player_idx, actor, weapon, muzzle_pos, angles, (s32)(uintptr_t)(dir), target_actor);
        if (proj != NULL) {
            VisualComponent_SetBlendLayer(proj, player_idx);
        }
    }
}

void Ai_TriggerInstantKill(AiActor *actor) {
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    s32 hurt_mode;

    actor->health = -1.0f;
    player_data->door_crush_timer = 0;
    player_data->attacker_actor = (OpaquePtr)(uintptr_t)(u32)((s32)(uintptr_t)(player_data->attacker_actor) & (s32)0xFFFE1FFFU);
    hurt_mode = (actor->health > 0.0f) ? 1 : 0;
    Sfx_PlayPlayerHurtLine(actor, 1, hurt_mode);
    Player_UpdateDamageFlash(actor);
    Player_HandleWeaponHit(actor, 2);
}

f32 Ai_ClampStickAxis(f32 value, f32 limit) {
    if (value < -limit) {
        return -limit;
    }
    if (value > limit) {
        return limit;
    }
    return value;
}

s32 Ai_IsNearZeroInput(f32 val) {
    return (val <= 0.0002f && val >= -0.0002f);
}

static s32 Ai_IsDualWieldOrTurret(AiActor *actor, AiWeaponDef *weapon) {
    return ((weapon->behavior_flags & 0xCU) != 0U) || (actor->action_mode == AI_ACTION_MOUNTED_TURRET);
}

f32 Ai_ApplyStickyAxisStep(f32 target_val, f32 cur_val, f32 rate, f32 deadzone, f32 clamp_limit) {
    f32 next_val = ((target_val - cur_val) * rate) + cur_val;

    if (Ai_IsNearZeroInput(target_val) && Math_Fabsf(next_val) < deadzone) {
        return 0.0f;
    }
    return Ai_ClampStickAxis(next_val, clamp_limit);
}

void *Player_SpawnHudWeaponModel(s32 model_id, s16 layer_id) {
    AiActor *model_actor = Ai_AsActor(Actor_AllocAndInsertHead(0, 0, 0));

    if (model_actor != NULL) {
        Vec3_Zero(&model_actor->pos);
        Vec3_Zero(&model_actor->rot);
        VisualComponent_SetDepthLayer(model_actor, layer_id);
        Anim_InitActorRig(model_actor, Anim_FindDefaultCharacterIndex(), 2, 0);
        model_actor->type = AI_ACTOR_KIND_HUD_ICON;
        model_actor->owner = (OpaquePtr)(uintptr_t)(u32)(model_id);
        model_actor->team_or_slot = 0xE;
        model_actor->lifecycle_state = AI_LIFECYCLE_SPAWN;
        model_actor->model_flags |= 0x3400U;
    }
    return model_actor;
}

void Player_BeginWeaponSwitch(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiActorAnimState *anim_state = actor->anim_state;
    s8 fallback_weapon = (gStageMenu_BootConfig != 0) ? (s8)AI_WEAPON_BOND_LASER_OR_ROCKET : (s8)AI_WEAPON_SNIPER_RIFLE;
    s8 cur_weapon = anim_state->current_weapon;

    if ((u32)(s32)cur_weapon >= 0x27U) {
        return;
    }

    switch ((AiWeaponId)cur_weapon) {
    case AI_WEAPON_NONE:
    case AI_WEAPON_BOND_LASER_OR_ROCKET:
    case AI_WEAPON_WATCH_KEYCHAIN:
    case AI_WEAPON_GADGET_35:
    case AI_WEAPON_GADGET_36:
    case AI_WEAPON_GADGET_37:
    case AI_WEAPON_GADGET_38:
        return;
    case AI_WEAPON_WATCH_LASER:
    case AI_WEAPON_WATCH_DART:
    case AI_WEAPON_WATCH_GRAPPLE:
    case AI_WEAPON_WATCH_STUN:
    case AI_WEAPON_FLASHLIGHT:
    case AI_WEAPON_GRENADE:
    case AI_WEAPON_REMOTE_MINE:
    case AI_WEAPON_PROXIMITY_MINE:
    case AI_WEAPON_TIMED_MINE:
        anim_state->pending_weapon = fallback_weapon;
        Player_SwitchPreviousWeapon(actor);
        return;
    default:
        while ((Ai_GetWeaponDef(anim_state->current_weapon)->flags & 0x8000U) == 0U) {
            anim_state->current_weapon = (s8)((u8)anim_state->current_weapon - 1U);
            anim_state = actor->anim_state;
        }
        actor->anim_state->pending_weapon = fallback_weapon;
        Player_SwitchPreviousWeapon(actor);
        player_data->viewmodel->lifecycle_state = AI_VM_STATE_DROP_PREP;
        return;
    }
}

void Player_SetEquipTransitionState(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiActorAnimState *anim_state = actor->anim_state;
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    s16 next_state = AI_VM_STATE_EQUIP_IN;

    anim_state->pending_weapon = anim_state->current_weapon;
    if (Ai_GetWeaponDef(anim_state->previous_weapon)->equip_anim_id == 0U) {
        next_state = AI_VM_STATE_EQUIP_DONE;
    }
    player_data->viewmodel->lifecycle_state = next_state;
}

void Player_UpdateWeaponEquip(void *player, f32 *aim_dir) {
    AiActor *actor = Ai_AsActor(player);
    AiActorAnimState *anim_state = actor->anim_state;
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiWeaponDef *cur_weapon = Ai_GetWeaponDef(anim_state->current_weapon);
    AiWeaponDef *prev_weapon = Ai_GetWeaponDef(anim_state->previous_weapon);
    AiWeaponDef *pose_weapon = cur_weapon;
    s32 player_idx = player_data->player_index;
    s32 is_mp = (gStageMenu_BootConfig != 0) ? 1 : 0;
    AiActor *viewmodel = player_data->viewmodel;
    Vec3f hold_pos;

    switch ((AiViewmodelState)viewmodel->lifecycle_state) {
    case AI_VM_STATE_IDLE:
        if ((viewmodel->anim_state->clip_flags & 0x10U) != 0U) {
            anim_state = actor->anim_state;
            if (anim_state->pending_weapon != anim_state->current_weapon) {
                anim_state->previous_weapon = anim_state->current_weapon;
                actor->anim_state->current_weapon = actor->anim_state->pending_weapon;
                Ai_StopVoiceIfActive(player_data);
                Player_SetEquipTransitionState(actor);
            }
        }
        break;

    case AI_VM_STATE_ALT_HOLD:
        Player_ResetWeaponScale(actor);
        if (viewmodel->anim_state->cur_anim_id == 0x21) {
            Player_UpdateWeaponFiringAnim(actor, Ai_WeaponDefAsAimPtr(cur_weapon));
        }
        if ((player_data->viewmodel->anim_state->clip_flags & 0x10U) != 0U) {
            if ((Player_ReloadWeapon(actor, 1) & 0xFF) == 0) {
                player_data->viewmodel->lifecycle_state = AI_VM_STATE_IDLE;
                Player_BeginWeaponSwitch(actor);
            }
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_EQUIP_DONE;
        }
        break;

    case AI_VM_STATE_FIRE_HOLD:
    case AI_VM_STATE_FIRE_LOOP:
        if ((viewmodel->anim_state->clip_flags & 0x10U) != 0U) {
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_IDLE;
        }
        break;

    case AI_VM_STATE_RELOAD:
        if ((viewmodel->anim_state->clip_flags & 0x10U) != 0U) {
            Player_ReloadWeapon(actor, 0);
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_IDLE;
            if (Stats_GetCounterB(player_idx, 0xE) != 0) {
                Stats_SetWeaponUsedFlag(player_idx, 0xE);
            }
        }
        break;

    case AI_VM_STATE_EQUIP_IN:
    case AI_VM_STATE_DROP_PREP:
        pose_weapon = prev_weapon;
        Player_ResetWeaponScale(actor);
        Ai_ResetActorClipAndStart(viewmodel, prev_weapon->equip_anim_id);
        Anim_StartActorActionState(actor, actor->anim_state->previous_weapon);
        viewmodel = player_data->viewmodel;
        if (viewmodel->lifecycle_state == AI_VM_STATE_DROP_PREP) {
            viewmodel->lifecycle_state = AI_VM_STATE_DROP_ACTIVE;
            viewmodel = player_data->viewmodel;
        }
        if (viewmodel->lifecycle_state == AI_VM_STATE_EQUIP_IN) {
            viewmodel->lifecycle_state = AI_VM_STATE_EQUIP_HOLD;
        }
        break;

    case AI_VM_STATE_EQUIP_HOLD:
    case AI_VM_STATE_DROP_ACTIVE:
        pose_weapon = prev_weapon;
        if ((viewmodel->anim_state->clip_flags & 0x10U) != 0U) {
            if (viewmodel->lifecycle_state == AI_VM_STATE_DROP_ACTIVE) {
                if (gStageMenu_BootConfig == 0) {
                    AiActor *dropped = Ai_AsActor(Weapon_SpawnDroppedFromActor(actor, 0, (u16)(s32)actor->anim_state->previous_weapon));
                    if (dropped != NULL) {
                        AiCameraState *cam = Ai_GetCamera(player_idx);
                        AiDroppedWeaponData *drop_data = Ai_AsDroppedWeaponData(dropped->data);
                        f32 cos_p = Math_CosRadians(cam->pitch_rad);
                        f32 sin_p = Math_SinRadians(cam->pitch_rad);
                        f32 sin_y = Math_SinRadians(cam->yaw_rad);
                        f32 sin_y_again;

                        (void)Math_CosRadians(cam->yaw_rad);
                        drop_data->vel.x = sin_y * cos_p;
                        sin_y_again = Math_SinRadians(cam->yaw_rad);
                        drop_data->vel.y = -sin_y;
                        drop_data->vel.z = sin_y_again * sin_p;
                        drop_data->lifetime_ticks = 0x96;
                        drop_data->despawn_flag = 0;
                        drop_data->bounce_flag = 0;
                        drop_data->spin_timer = 0x384;
                    }
                    player_data->weapons[(s32)actor->anim_state->previous_weapon].unlocked = 0;
                } else if (actor->anim_state->previous_weapon == AI_WEAPON_Q_GOGGLES) {
                    player_data->camera_gadget_state = 0;
                }
                player_data->viewmodel->lifecycle_state = AI_VM_STATE_EQUIP_DONE;
            }
            anim_state = actor->anim_state;
            if (anim_state->pending_weapon != anim_state->current_weapon) {
                anim_state->current_weapon = anim_state->pending_weapon;
            }
        }
        break;

    case AI_VM_STATE_EQUIP_DONE:
        Player_CancelReloadAndEquip(Ai_PtrAsS32Val(actor));
        Anim_TriggerActorSecondaryAction(actor, actor->anim_state->current_weapon);
        if (cur_weapon->idle_anim_id != 0U) {
            Ai_ResetActorClipAndStart(player_data->viewmodel, cur_weapon->idle_anim_id);
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_LOWER_DONE;
        } else if (cur_weapon->fire_anim_id != 0U) {
            Ai_ResetActorClipAndStart(player_data->viewmodel, cur_weapon->fire_anim_id);
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_LOWER_DONE;
        } else {
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_IDLE;
        }
        break;

    case AI_VM_STATE_HOLSTER_SWITCH:
        Anim_TriggerActorSecondaryAction(actor, actor->anim_state->previous_weapon);
        if (cur_weapon->idle_anim_id != 0U) {
            Ai_ResetActorClipAndStart(player_data->viewmodel, cur_weapon->idle_anim_id);
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_EQUIP_HOLD;
        } else if (cur_weapon->fire_anim_id != 0U) {
            Ai_ResetActorClipAndStart(player_data->viewmodel, cur_weapon->fire_anim_id);
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_EQUIP_HOLD;
        } else {
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_IDLE;
        }
        break;

    case AI_VM_STATE_LOWER_DONE:
        if ((viewmodel->anim_state->clip_flags & 0x10U) != 0U) {
            if ((cur_weapon->behavior_flags & 0x4U) != 0U) {
                Sfx_PlayUiSound(0x1DF);
            }
            player_data->burst_timer = 0;
            Player_UpdateWeaponScale(actor);
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_IDLE;
        }
        anim_state = actor->anim_state;
        if (anim_state->pending_weapon != anim_state->current_weapon) {
            anim_state->previous_weapon = anim_state->current_weapon;
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_HOLSTER_SWITCH;
        }
        break;

    default:
        break;
    }

    hold_pos = (is_mp != 0) ? pose_weapon->hold_offset_mp : pose_weapon->hold_offset_sp;
    if (is_mp == 0) {
        AiCameraState *cam = Ai_GetCamera(player_idx);
        if (cam->zoom_blend > 0.0f) {
            f32 blend = cam->zoom_blend * 2.5f;
            f32 inv = 1.0f - blend;
            hold_pos.x = (hold_pos.x * inv) + (pose_weapon->hold_offset_mp.x * blend);
            hold_pos.y = (hold_pos.y * inv) + (pose_weapon->hold_offset_mp.y * blend);
            hold_pos.z = (hold_pos.z * inv) + (pose_weapon->hold_offset_mp.z * blend);
        }
    }
    viewmodel = player_data->viewmodel;
    viewmodel->pos.x = hold_pos.x + aim_dir[0];
    viewmodel->pos.y = hold_pos.y + aim_dir[1];
    viewmodel->pos.z = hold_pos.z + aim_dir[2];
    Anim_AdvanceActorPose(viewmodel);
}

void Player_TriggerViewmodelAnim(void *model, u16 anim_id) {
    AiActor *viewmodel = Ai_AsActor(model);
    u16 resolved_anim = anim_id;

    if (resolved_anim != 0U) {
        if (gStageMenu_BootConfig != 0) {
            resolved_anim += 1U;
            Anim_ResetActorActionFromProfile(viewmodel->owner);
        }
        Ai_ResetActorClipAndStart(viewmodel, resolved_anim);
    }
}

void Player_PlayViewmodelAction(void *player_state, void *model, u16 anim_id) {
    AiPlayerData *player_data = Ai_AsPlayerData(player_state);
    AiActor *viewmodel = Ai_AsActor(model);

    if (gStageMenu_BootConfig != 0) {
        Anim_UpdateActorTurnRate(viewmodel->owner);
    }
    if (anim_id != 0U) {
        player_data->viewmodel->lifecycle_state = AI_VM_STATE_FIRE_LOOP;
        Ai_ResetActorClipAndStart(viewmodel, anim_id);
    }
}

void Player_StartWeaponReloadAnim(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiActor *viewmodel = player_data->viewmodel;
    AiWeaponDef *weapon = Ai_GetWeaponDef(actor->anim_state->current_weapon);
    u8 model_override = weapon->has_model_override;
    s8 player_idx = player_data->player_index;

    if (model_override != 0xFFU) {
        Anim_InitActorRig(viewmodel, model_override, 2, 0);
        if (weapon->fire_anim_id != 0U) {
            Ai_ResetActorClipAndStart(viewmodel, weapon->fire_anim_id);
        } else {
            player_data->viewmodel->lifecycle_state = AI_VM_STATE_RELOAD;
            Player_TriggerViewmodelAnim(viewmodel, weapon->reload_anim_id);
        }
        VisualComponent_SetDepthLayer(viewmodel, player_idx);
        return;
    }
    TwineVisualComponent_ClearRenderFlags(viewmodel);
}

void Player_ApplyViewmodelPitch(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiCameraState *cam = Ai_GetCamera(player_data->player_index);

    player_data->viewmodel->rot.x = (f32)((f64)(player_data->viewmodel_recoil_z * 651.8986f) +
                                          ((((f64)player_data->crosshair_y * 30.0) / (f64)cam->fov_y) * 11.377777777777778));
    player_data->viewmodel->rot.y = (f32)(2048.0 - ((f64)cam->aspect_ratio * 11.377777777777778 *
                                                    (((f64)player_data->crosshair_x * 30.0) / (f64)cam->fov_y)));
    player_data->viewmodel->rot.z = -2048.0f;
}

void Player_UpdateViewmodelIdleSway(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiActor *mount = player_data->mount_actor;
    Vec3f sway_offset;
    f32 turn_delta = 0.0f;
    f32 walk_phase;
    f32 idle_phase;

    sway_offset.x = player_data->move_strafe_speed * 0.15f;
    sway_offset.y = 0.0f;
    sway_offset.z = 0.0f;
    if ((f64)Math_Fabsf(player_data->turn_rate) > 1.0) {
        turn_delta = player_data->turn_rate * 0.0012077295f;
    }
    walk_phase = player_data->hud_health_display + player_data->move_forward_speed;
    player_data->crosshair_x += turn_delta;
    player_data->hud_health_display = walk_phase;
    if (mount != NULL) {
        player_data->hud_health_display = walk_phase + (Ai_AsSkiMount(mount)->speed * 0.2f);
    }
    sway_offset.x += Math_CosRadians(player_data->hud_health_display) * 0.01f;
    sway_offset.y += Math_Fabsf(Math_SinRadians(player_data->hud_health_display)) * 0.01f;
    sway_offset.z += player_data->viewmodel_recoil_y;
    idle_phase = player_data->viewmodel_pitch + 0.052359883f;
    player_data->viewmodel_pitch = idle_phase;
    player_data->viewmodel_recoil_y = (f32)((f64)player_data->viewmodel_recoil_y * 0.75);
    player_data->viewmodel_recoil_z = (f32)((f64)player_data->viewmodel_recoil_z * 0.75);
    sway_offset.x += Math_CosRadians(idle_phase) * 0.001f;
    sway_offset.y += Math_SinRadians(player_data->viewmodel_pitch * 1.7f) * 0.001f;
    Player_ApplyViewmodelPitch(actor);
    Player_UpdateWeaponEquip(actor, &sway_offset.x);
}

void Player_UpdateCrosshairState(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiOverlayElem *crosshair = player_data->crosshair_elem;

    if (crosshair != NULL) {
        u32 divisor = (gHud_DrawSplitscreenBorders_Flag != 0) ? 1U : 2U;
        AiCameraState *cam = Ai_GetCamera(player_data->player_index);
        f32 center_x = cam->center_x;
        f32 center_y = cam->center_y;

        crosshair->pos_x = (s16)((s32)((center_x * player_data->crosshair_x) + center_x) - ((s32)(u16)crosshair->width >> 1));
        crosshair->pos_y = (s16)((s32)((center_y * -player_data->crosshair_y) + center_y) - (s32)((u32)crosshair->height_or_stride / divisor));
    }
}

void Player_UpdateWeaponAimPose(void *player, f32 *aim_dir) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    s8 player_idx = player_data->player_index;
    AiWeaponDef *weapon = Ai_GetWeaponDef(actor->anim_state->current_weapon);

    if (gStageMenu_BootConfig == 0 || gHud_UpdatePlayerDisplay_Buffer[0] != 0U) {
        if (weapon->has_model_override != 0xFFU) {
            player_data->viewmodel->anim_state->right_hand_model = ModelAsset_GetEntry(weapon->viewmodel_entry_id, weapon->model_bank_id);
        }
        actor->anim_state->left_hand_model = ModelAsset_GetEntry(weapon->third_person_entry_id, weapon->model_bank_id);
        if ((weapon->behavior_flags & 0xC00U) != 0U && aim_dir != NULL) {
            AiCameraState *cam = Ai_GetCamera(player_idx);
            AiActor *viewmodel = player_data->viewmodel;
            AiModelLocator *loc = &viewmodel->anim_state->muzzle_locs[weapon->muzzle_locator_idx];
            f32 basis[9];
            Vec3f muzzle_pos;
            f32 dist;
            AiActor *flash = NULL;

            Ai_BuildCameraBasisMatrix(cam->pitch_rad * 651.8986f, -(cam->yaw_rad * 651.8986f), basis);
            muzzle_pos.x = -loc->pos.x;
            muzzle_pos.y = -loc->pos.y;
            muzzle_pos.z = loc->pos.z;
            Math_Matrix3x3TransformVec3InPlace(basis, &muzzle_pos);
            muzzle_pos.x += cam->world_pos.x;
            muzzle_pos.y += cam->world_pos.y;
            muzzle_pos.z += cam->world_pos.z;
            dist = Vec3_Distance(&muzzle_pos, aim_dir);
            if ((weapon->behavior_flags & 0x800U) != 0U) {
                flash = Ai_AsActor(Vfx_SpawnBillboard(actor->room, &muzzle_pos.x, NULL, NULL, 1.0f, 1.0f, 0x16, 0x1B, 0x22, 0x8020U, 0x80808021U));
                flash->model_flags |= 0x100000U;
            }
            if ((weapon->behavior_flags & 0x400U) != 0U) {
                flash = Ai_AsActor(Vfx_SpawnBillboard(actor->room, &muzzle_pos.x, NULL, NULL, 1.0f, 1.0f, (s32)(TwineRandom_Range(4U) + 0x17U), 0x1B, 0x22, 0x8080U, 0x80808081U));
                flash->model_flags |= 0x100000U;
            }
            if (flash != NULL) {
                f32 dx = muzzle_pos.x - aim_dir[0];
                f32 dy = muzzle_pos.y - aim_dir[1];
                f32 dz = muzzle_pos.z - aim_dir[2];

                flash->anim_time = dist;
                flash->model_flags |= 0x8000U;
                Vec3_ToPitchYawLength(&flash->rot, dx, dy, dz);
                flash->rot.z = 0.0f;
                flash->rot.x = -flash->rot.x;
            }
        }
    }
}

void Player_UpdateWeaponFiringAnim(void *player, f32 *aim_dir) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    s8 player_idx = player_data->player_index;
    AiCameraState *cam = Ai_GetCamera(player_idx);
    AiWeaponDef *weapon = Ai_AimPtrAsWeaponDef(aim_dir);

    if (player_data->gadget_overlay_id == 0U) {
        Vec3f eye_pos = cam->world_pos;
        Vec3f ray_dir;
        Vec3f hit_pos;
        Vec3f norm_dir;
        Vec3f fire_angles;
        f32 basis[9];
        f32 pitch_bin = cam->pitch_rad * 651.8986f;
        f32 yaw_bin = -(cam->yaw_rad * 651.8986f);

        ray_dir.x = -((cam->center_x * player_data->crosshair_x) / cam->fov_y) / cam->aspect_x;
        ray_dir.y = ((cam->center_y * player_data->crosshair_y) / cam->fov_y) / cam->aspect_y;
        ray_dir.z = 1.0f;
        Ai_BuildCameraBasisMatrix(pitch_bin, yaw_bin, basis);
        Math_Matrix3x3TransformVec3InPlace(basis, &ray_dir);
        Vec3_Normalize(&ray_dir, &ray_dir);
        ray_dir.x = (ray_dir.x * 256.0f) + eye_pos.x;
        ray_dir.y = (ray_dir.y * 256.0f) + eye_pos.y;
        ray_dir.z = (ray_dir.z * 256.0f) + eye_pos.z;

        if ((Ai_GetWeaponDef(actor->anim_state->current_weapon)->behavior_flags & 0x8U) != 0U) {
            *Ai_GetAimCachePos(player_idx) = ray_dir;
        }

        if ((Light_CollectAffectingLights(&eye_pos, &ray_dir, cam->room, &hit_pos, NULL, 0, player_data->player_actor_ptr, 0, 0) & 0xFF) == 0) {
            AiActor *laser_target = Ai_GetGrappleTargetActor();
            if (player_data->viewmodel->lifecycle_state == AI_VM_STATE_IDLE &&
                actor->anim_state->current_weapon == AI_WEAPON_BOND_LASER_OR_ROCKET &&
                laser_target != NULL && laser_target->lifecycle_state == AI_ACTOR_KIND_WATCH_LASER_TARGET) {
                AiWeaponDef *special_weapon = Ai_GetWeaponDef(0x25);
                if (Vec3_Distance(&eye_pos, &hit_pos) < special_weapon->fire_rate_scale) {
                    Ai_StopVoiceIfActive(player_data);
                    player_data->burst_remaining = (s32)(s16)special_weapon->burst_limit;
                    weapon = special_weapon;
                    Player_PlayViewmodelAction(player_data, player_data->viewmodel, special_weapon->shoot_anim_id);
                }
            }
            Player_UpdateWeaponAimPose(actor, &hit_pos.x);
            hit_pos.x -= eye_pos.x;
            hit_pos.y -= eye_pos.y;
            hit_pos.z -= eye_pos.z;
            Vec3_Normalize(&norm_dir, &hit_pos);
            Vec3_ToPitchYawFast(&fire_angles, hit_pos.x, hit_pos.y, hit_pos.z);
            fire_angles.z = 0.0f;
            fire_angles.x = -fire_angles.x;
            Player_PlayViewmodelEquipAnim(actor);
            Ai_SpawnProjectileBurst(player_idx, actor, weapon, &eye_pos, &fire_angles, &norm_dir, player_data->player_actor_ptr);
        } else {
            hit_pos.x = ray_dir.x - eye_pos.x;
            hit_pos.y = ray_dir.y - eye_pos.y;
            hit_pos.z = ray_dir.z - eye_pos.z;
            Vec3_Normalize(&norm_dir, &hit_pos);
            Vec3_ToPitchYawFast(&fire_angles, hit_pos.x, hit_pos.y, hit_pos.z);
            fire_angles.z = 0.0f;
            fire_angles.x = -fire_angles.x;
            Player_PlayViewmodelEquipAnim(actor);
            Ai_SpawnProjectileBurst(player_idx, actor, weapon, &eye_pos, &fire_angles, &norm_dir, player_data->player_actor_ptr);
            Player_UpdateWeaponAimPose(actor, &ray_dir.x);
        }

        if (weapon->has_model_override != 0xFFU && (weapon->behavior_flags & 0x100U) != 0U && gStageMenu_BootConfig == 0) {
            PropEffect_SpawnDebrisShard(actor, &player_data->viewmodel->anim_state->muzzle_locs[weapon->muzzle_locator_idx]);
        }
        player_data->viewmodel_recoil_y -= weapon->pitch_kick;
        player_data->viewmodel_recoil_z += weapon->recoil_impulse;
        if (weapon->is_auto_mode == 0U && weapon->on_fire_cb != NULL) {
            weapon->on_fire_cb(actor, weapon->on_fire_cb);
        }
    }
}

static void Ai_ExecuteWeaponShot(AiActor *actor, AiPlayerData *player_data, AiWeaponDef *weapon, s32 player_idx) {
    if (gAi_ExecuteWeaponShot_Buffer[0] == 0U && (weapon->behavior_flags & 0x80U) == 0U) {
        Ai_PlayWeaponSfx(actor, weapon->dry_fire_sfx_id);
        return;
    }
    gAi_ExecuteWeaponShot_State_1 |= 0x10000U;
    gAi_ExecuteWeaponShot_State_2 = weapon->sound_radius;
    if (weapon->mode_loop_sfx[player_data->weapons[actor->anim_state->current_weapon].fire_mode] != 0U &&
        player_data->active_voice_handle == -1) {
        if (actor->type == AI_ACTOR_KIND_GUARD) {
            player_data->active_voice_handle = Sfx_PlayAtPosById((s32)weapon->loop_fire_sfx_id, Ai_Vec3AsU16Pos(&actor->pos));
        } else {
            Sfx_PlayUiSound((s32)weapon->mode_loop_sfx[player_data->weapons[actor->anim_state->current_weapon].fire_mode]);
        }
    }
    if (actor->type == AI_ACTOR_KIND_PLAYER) {
        Rumble_StartPulse(player_idx, 5, weapon->rumble_strength);
    }
    player_data->burst_timer = (s16)weapon->fire_delay;
    Player_PlayViewmodelAction(player_data, player_data->viewmodel, weapon->shoot_anim_id);
    if ((weapon->behavior_flags & 0x4000U) != 0U) {
        player_data->viewmodel->lifecycle_state = AI_VM_STATE_ALT_HOLD;
        return;
    }
    Player_UpdateWeaponFiringAnim(actor, Ai_WeaponDefAsAimPtr(weapon));
}

void Player_UpdateWeaponCombat(void *player, f32 *aim_dir) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    s8 player_idx = player_data->player_index;
    AiWeaponDef *weapon = Ai_GetWeaponDef(actor->anim_state->current_weapon);
    s8 fire_trigger_flag = Ai_PtrToS8Flag(aim_dir);
    s32 can_fire = 1;

    if (Stats_GetCounterD(player_idx, 0x12) != 0 && actor->room != NULL) {
        AiRoomNode *cur_room = actor->room;
        AiRoomNode *portal_list = cur_room->portal_next;

        while (cur_room != NULL) {
            AiActor *room_actor = cur_room->actor_head;
            while (room_actor != NULL) {
                u16 rtype = room_actor->type;
                if ((rtype >= AI_ACTOR_KIND_SWITCH_MIN && rtype <= AI_ACTOR_KIND_SWITCH_MAX) ||
                    (rtype >= AI_ACTOR_KIND_SPECIAL_PROP_MIN && rtype <= AI_ACTOR_KIND_SPECIAL_PROP_MAX)) {
                    if (room_actor->room == actor->room && room_actor->data != NULL &&
                        (Ai_AsDoorData(room_actor->data)->interact_flags & 0x800U) != 0U) {
                        s32 unused_yaw;
                        if ((GuardAI_IsWithinLookCone(actor, &room_actor->pos, &unused_yaw, 2048.0f) & 0xFF) != 0 &&
                            Vec3_DistanceApprox(&room_actor->pos, &actor->pos) < 1.5f) {
                            room_actor->flags |= 0x800U;
                            can_fire = 0;
                        }
                    }
                } else if (rtype == AI_ACTOR_KIND_DOOR_OR_OBJECT) {
                    AiDoorOrSwitchData *door_data = Ai_AsDoorData(room_actor->data);
                    s32 is_openable = 0;

                    switch ((AiDoorBehaviorClass)door_data->door_behavior) {
                    case AI_DOOR_CLASS_4:
                    case AI_DOOR_CLASS_5:
                    case AI_DOOR_CLASS_16:
                    case AI_DOOR_CLASS_17:
                        is_openable = (door_data->lock_state == 0U) ? 1 : 0;
                        break;
                    case AI_DOOR_CLASS_10:
                    case AI_DOOR_CLASS_11:
                    case AI_DOOR_CLASS_12:
                    case AI_DOOR_CLASS_13:
                    case AI_DOOR_CLASS_20:
                        is_openable = 1;
                        break;
                    case AI_DOOR_CLASS_6:
                    case AI_DOOR_CLASS_7:
                    case AI_DOOR_CLASS_8:
                    case AI_DOOR_CLASS_9:
                    case AI_DOOR_CLASS_14:
                    case AI_DOOR_CLASS_15:
                    case AI_DOOR_CLASS_18:
                    case AI_DOOR_CLASS_19:
                    default:
                        is_openable = 0;
                        break;
                    }

                    if (is_openable != 0) {
                        s32 unused_yaw;
                        if ((GuardAI_IsWithinLookCone(actor, &room_actor->pos, &unused_yaw, 2048.0f) & 0xFF) != 0 &&
                            Vec3_DistanceApprox(&room_actor->pos, &actor->pos) < 3.0f &&
                            Vec3_DistanceXZ(&room_actor->pos, &actor->pos) < 2.0f &&
                            (room_actor->lifecycle_state == AI_LIFECYCLE_SPAWN || room_actor->lifecycle_state == AI_LIFECYCLE_RESPAWNING)) {
                            if (actor->room == room_actor->room) {
                                room_actor->flags |= 0x8U;
                            } else {
                                room_actor->flags &= ~0x8U;
                            }
                            Actor_NotifyRadius(Ai_RoomAsActorSlotPtr(room_actor->room), 2, 0x20000, &room_actor->pos, 0.0f, 1);
                            room_actor->flags |= 0x800U;
                            can_fire = 0;
                        }
                    }
                }
                room_actor = room_actor->room_next;
            }
            if (portal_list != NULL) {
                cur_room = portal_list->portal_next;
                portal_list = portal_list->next;
            } else {
                cur_room = NULL;
            }
        }
    }

    if (player_data->fire_cooldown >= 0) {
        player_data->fire_cooldown -= 1;
        return;
    }

    if (can_fire != 0 && Stats_GetCounterD(player_idx, 0x12) != 0 && player_data->viewmodel->lifecycle_state == AI_VM_STATE_IDLE) {
        if ((Player_ReloadWeapon(actor, 1) & 0xFF) != 0) {
            Ai_StopVoiceIfActive(player_data);
            player_data->fire_cooldown = (s16)weapon->reload_duration;
            player_data->clip_ammo_remaining = weapon->fire_mode_clip[player_data->weapons[actor->anim_state->current_weapon].fire_mode];
            if (player_data->viewmodel != NULL) {
                player_data->viewmodel->lifecycle_state = AI_VM_STATE_RELOAD;
                Player_TriggerViewmodelAnim(player_data->viewmodel, weapon->reload_anim_id);
                return;
            }
            Ai_PlayWeaponSfx(actor, weapon->reload_sfx_id);
            return;
        }
    }

    if (Stats_GetCounterB(player_idx, 0xE) == 0) {
        player_data->clip_ammo_remaining = 0;
    } else if ((Player_ConsumeAmmo(actor, weapon->ammo_type, 0) & 0xFF) == 0) {
        if (actor->anim_state->current_weapon != AI_WEAPON_FLASHLIGHT || Stats_GetCounterA(player_idx, 0x18) == 0) {
            player_data->dry_fire_sfx_timer -= 1;
            if (player_data->dry_fire_sfx_timer < 0) {
                player_data->dry_fire_sfx_timer = 0xF;
                Ai_PlayWeaponSfx(actor, weapon->dry_fire_sfx_id);
            }
        }
    } else if (player_data->burst_remaining > 0) {
        player_data->burst_remaining -= 1;
        if (player_data->burst_remaining == 0 && weapon->burst_limit > 0 && player_data->viewmodel->lifecycle_state == AI_VM_STATE_IDLE) {
            Ai_ExecuteWeaponShot(actor, player_data, weapon, player_idx);
        }
        return;
    }

    if (Stats_GetCounterB(player_idx, 0xE) == 0 && (Player_ConsumeAmmo(actor, weapon->ammo_type, 0) & 0xFF) == 0) {
        if (player_data->viewmodel->lifecycle_state == AI_VM_STATE_IDLE) {
            if (actor->anim_state->current_weapon == AI_WEAPON_FLASHLIGHT && Stats_GetCounterA(player_idx, 0x18) != 0) {
                return;
            }
            Ai_StopVoiceIfActive(player_data);
            if ((Player_ReloadWeapon(actor, 1) & 0xFF) != 0) {
                player_data->fire_cooldown = (s16)weapon->reload_duration;
                player_data->clip_ammo_remaining = weapon->fire_mode_clip[player_data->weapons[actor->anim_state->current_weapon].fire_mode];
                player_data->burst_timer = 0;
                if (player_data->viewmodel != NULL) {
                    player_data->viewmodel->lifecycle_state = AI_VM_STATE_RELOAD;
                    Player_TriggerViewmodelAnim(player_data->viewmodel, weapon->reload_anim_id);
                    return;
                }
                Ai_PlayWeaponSfx(actor, weapon->reload_sfx_id);
                return;
            }
            Player_BeginWeaponSwitch(actor);
        }
        return;
    }

    if (Stats_GetCounterD(player_idx, 0xE) != 0 || fire_trigger_flag == 1) {
        if (player_data->fire_cooldown == -1 && player_data->burst_timer == 0) {
            if (weapon->burst_limit > 0) {
                player_data->burst_remaining = (s32)weapon->burst_limit;
            }
            if (player_data->viewmodel->lifecycle_state == AI_VM_STATE_IDLE ||
                player_data->viewmodel->lifecycle_state == AI_VM_STATE_FIRE_LOOP) {
                if ((Player_ConsumeAmmo(actor, weapon->ammo_type, weapon->ammo_type) & 0xFF) != 0) {
                    player_data->clip_ammo_remaining = weapon->fire_mode_clip[player_data->weapons[actor->anim_state->current_weapon].fire_mode];
                    player_data->burst_timer = (s16)weapon->fire_delay;
                    Ai_ExecuteWeaponShot(actor, player_data, weapon, player_idx);
                    return;
                }
            }
        }
    }

    if (player_data->burst_timer > 0) {
        s32 vm_state = player_data->viewmodel->lifecycle_state;
        player_data->burst_timer -= 1;
        if ((vm_state == AI_VM_STATE_IDLE || vm_state == AI_VM_STATE_FIRE_LOOP || vm_state == AI_VM_STATE_ALT_HOLD) &&
            player_data->burst_timer == 0) {
            player_data->clip_ammo_remaining -= 1;
            if ((s16)player_data->clip_ammo_remaining <= 0) {
                Ai_StopVoiceIfActive(player_data);
                player_data->burst_timer = 0;
                return;
            }
            if ((Player_ConsumeAmmo(actor, weapon->ammo_type, weapon->ammo_type) & 0xFF) == 0) {
                player_data->clip_ammo_remaining += 1;
                player_data->burst_timer = (s16)weapon->fire_delay;
                Ai_StopVoiceIfActive(player_data);
                return;
            }
            Ai_ExecuteWeaponShot(actor, player_data, weapon, player_idx);
        }
        return;
    }

    if (player_data->fire_cooldown <= 0) {
        Player_PlayViewmodelEquipAnim(actor);
    }
}

void Player_UpdateDualWeaponHands(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiActor *left_hand = player_data->left_hand;
    AiActor *right_hand = player_data->right_hand;
    AiActor *viewmodel = player_data->viewmodel;
    s8 player_idx = player_data->player_index;
    AiCameraState *cam = Ai_GetCamera(player_idx);
    AiWeaponDef *weapon = Ai_GetWeaponDef(actor->anim_state->current_weapon);

    TwineVisualComponent_ClearRenderFlags(left_hand);
    TwineVisualComponent_ClearRenderFlags(right_hand);
    if (viewmodel->lifecycle_state == AI_VM_STATE_IDLE &&
        Ai_IsDualWieldOrTurret(actor, weapon) != 0 &&
        left_hand != NULL && right_hand != NULL) {
        Vec3f eye_pos = cam->world_pos;
        Vec3f ray_dir;
        Vec3f hit_pos;
        Vec3f muzzle_pos;
        Vec3f hand_delta;
        f32 basis[9];
        s32 hit_type = 0;
        AiModelLocator *loc;
        f32 dist;

        ray_dir.x = -((cam->center_x * player_data->crosshair_x) / cam->fov_y) / cam->aspect_x;
        ray_dir.y = ((cam->center_y * player_data->crosshair_y) / cam->fov_y) / cam->aspect_y;
        ray_dir.z = 1.0f;
        Ai_BuildCameraBasisMatrix(cam->pitch_rad * 651.8986f, -(cam->yaw_rad * 651.8986f), basis);
        Math_Matrix3x3TransformVec3InPlace(basis, &ray_dir);
        Vec3_Normalize(&ray_dir, &ray_dir);
        ray_dir.x = (ray_dir.x * 256.0f) + eye_pos.x;
        ray_dir.y = (ray_dir.y * 256.0f) + eye_pos.y;
        ray_dir.z = (ray_dir.z * 256.0f) + eye_pos.z;

        if (actor->action_mode == AI_ACTION_MOUNTED_TURRET) {
            AiActor *turret = player_data->turret_actor;
            AiBeamData *turret_data = Ai_AsBeamData(turret->data);
            turret_data->velocity = ray_dir;
        }
        if ((Light_CollectAffectingLights(&eye_pos, &ray_dir, cam->room, &hit_pos, &hit_type, 0, player_data->player_actor_ptr, 1, 0) & 0xFF) != 0) {
            hit_pos = ray_dir;
        }

        loc = &viewmodel->anim_state->muzzle_locs[weapon->muzzle_locator_idx];
        muzzle_pos.x = -loc->pos.x;
        muzzle_pos.y = -loc->pos.y;
        muzzle_pos.z = loc->pos.z;
        Math_Matrix3x3TransformVec3InPlace(basis, &muzzle_pos);
        muzzle_pos.x += cam->world_pos.x;
        muzzle_pos.y += cam->world_pos.y;
        muzzle_pos.z += cam->world_pos.z;

        dist = Vec3_Distance(&muzzle_pos, &hit_pos);
        left_hand->anim_time = dist;
        left_hand->pos = muzzle_pos;
        hand_delta.x = muzzle_pos.x - hit_pos.x;
        hand_delta.y = muzzle_pos.y - hit_pos.y;
        hand_delta.z = muzzle_pos.z - hit_pos.z;
        Vec3_ToPitchYawFast(&left_hand->rot, hand_delta.x, hand_delta.y, hand_delta.z);
        left_hand->rot.z = 0.0f;
        left_hand->model_flags |= 0x10000U;
        left_hand->rot.x = -left_hand->rot.x;

        right_hand->model_flags |= 0x10000U;
        right_hand->pos = hit_pos;
        if (hit_type == 1) {
            right_hand->hand_side_flags = 0x40U;
            right_hand->variant_id = 0U;
            right_hand->hit_reaction_mode = 0U;
        } else {
            right_hand->hand_side_flags = 0xFFU;
            right_hand->variant_id = 0xFFU;
            right_hand->hit_reaction_mode = 0xFFU;
        }

        if ((actor->anim_state->motion_flags & 0x1U) != 0U &&
            (Ai_GetWeaponDef(actor->anim_state->current_weapon)->behavior_flags & 0x8U) != 0U) {
            *Ai_GetAimCachePos(player_idx) = hit_pos;
        }
        if (actor->action_mode == AI_ACTION_MOUNTED_TURRET) {
            AiActor *turret = player_data->turret_actor;
            AiBeamData *turret_data = Ai_AsBeamData(turret->data);
            turret_data->velocity = hit_pos;
        }
        if ((weapon->behavior_flags & 0x4U) != 0U) {
            f32 scale = (f32)(((f64)((dist * dist) / Ai_GetCameraFovScale())) + 1.0);
            right_hand->anim_time = scale;
            if ((f64)scale > 4.0) {
                right_hand->anim_time = 4.0f;
            }
            if (gStageMenu_BootConfig != 0) {
                if (gHud_UpdatePlayerDisplay_Buffer[0] != 0U) {
                    TwineVisualComponent_SetRenderFlags(left_hand);
                }
            } else {
                VisualComponent_SetDepthLayer(left_hand, player_data->player_index);
            }
            TwineVisualComponent_SetRenderFlags(right_hand);
        }
    }
}

void Player_UpdateMoveInput(void *player, f32 stick_mag, s32 move_flags) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    f32 abs_mag = Math_Fabsf(stick_mag);
    u8 next_zone = 0U;

    player_data->lean_target_pitch = Ai_S32ToF32(move_flags);
    if (abs_mag <= 0.2f) {
        next_zone = 1U;
    } else if (abs_mag >= 0.8f) {
        next_zone = 2U;
    }
    if (next_zone != 0U && next_zone != player_data->underwater_hurt_timer) {
        player_data->underwater_hurt_timer = next_zone;
        if (Ai_GetMissionHudBlock(player_data->player_index)->show_ammo != 0U) {
            player_data->lean_state = 2;
        }
    }
}

s32 Player_CheckWaterSubmersion(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    f32 target_mult;

    if (actor->pos.y <= (actor->room->meta->floor_height - 0.3f)) {
        actor->anim_state->motion_flags |= 0x200U;
        target_mult = 0.5f;
        if (gStageMenu_BootConfig == 0 && actor->lifecycle_state != AI_LIFECYCLE_DYING) {
            Sfx_PlayUiSound(0x1A8);
            Player_SetWeaponState(actor, 4);
            player_data->hazard_cooldown = 0xA;
            player_data->death_fade_state = AI_DEATH_FADE_NONE;
            player_data->lean_state = 2;
            player_data->vertical_velocity = 0.0f;
            actor->rot.x = 0.0f;
            actor->rot.z = 0.0f;
            TwineVisualComponent_ResetMotionMetrics(actor);
            actor->anim_state->clip_frame_timer = 0;
            Anim_StartActorClip(actor, 0x159);
        }
    } else {
        target_mult = 1.0f;
        actor->anim_state->motion_flags &= ~0x200U;
    }
    player_data->crouch_speed_mult = ((target_mult - player_data->crouch_speed_mult) * 0.01f) + player_data->crouch_speed_mult;
    return actor->action_mode == AI_ACTION_FREEFALL_OR_SLIDE;
}

void Player_UpdateFootstepTimers(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    u8 was_above_water;
    f32 depth;

    if (gStageMenu_BootConfig != 0) {
        gAi_ExecuteWeaponShot_Buffer[0] = 1U;
        return;
    }
    was_above_water = gAi_ExecuteWeaponShot_Buffer[0];
    depth = actor->room->meta->floor_height - actor->pos.y;
    if (was_above_water != 0U) {
        if (depth >= 0.601f) {
            gAi_ExecuteWeaponShot_Buffer[0] = 0U;
            Ai_StopVoiceIfActive(player_data);
        }
    } else if (depth <= 0.501f) {
        gAi_ExecuteWeaponShot_Buffer[0] = 1U;
        player_data->lean_state = 2;
        Sfx_PlayUiSound(0x1A8);
        if (gPlayer_UpdateFootstepTimers_State < 0x3F4) {
            s32 sfx_id = ((TwineRandom_Next() & 1U) != 0U) ? 0x1A9 : 0x1AA;
            Sfx_PlayUiSound(sfx_id);
        }
    }

    if (was_above_water == 0U) {
        f64 drain_rate;
        switch ((AiDifficultyLevel)gOvl_Difficulty[0]) {
        case AI_DIFFICULTY_SECRET_AGENT:
            drain_rate = 1.3;
            break;
        case AI_DIFFICULTY_00_AGENT:
            drain_rate = 1.5;
            break;
        default:
            drain_rate = 1.0;
            break;
        }
        gPlayer_UpdateFootstepTimers_State = (s16)((f64)gPlayer_UpdateFootstepTimers_State - drain_rate);
        if (gPlayer_UpdateFootstepTimers_State <= 0) {
            gPlayer_UpdateFootstepTimers_State = 0;
            actor->flags |= 0x02000000U;
        }
    } else {
        u16 breath = (u16)gPlayer_UpdateFootstepTimers_State + 8U;
        if (breath >= 0x547U) {
            breath = 0x546U;
        }
        gPlayer_UpdateFootstepTimers_State = (s16)breath;
    }
}
