/* Modular unit player/gadget_items: Gadget_NoopStub, Gadget_ShowCannotUseMessage, Gadget_ComputeDropPosition and helpers. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void Gadget_NoopStub(void) {
}

void Gadget_ShowCannotUseMessage(void) {
    Hud_QueueTextMessage(0, Player_GetCameraSlot(0), Text_GetStringPtr(0xF2, NULL), -1, -1, 1, 0, 0, 5, 0, 0x3C);
}

void Gadget_ComputeDropPosition(void *entity, f32 *dir, f32 *origin) {
    PropActor *actor = entity;
    Vec3f *dir_vec = (Vec3f *)dir;
    Vec3f *origin_vec = (Vec3f *)origin;

    actor->pos.x = origin_vec->x + (dir_vec->x * actor->prop_def->radius);
    actor->pos.y = origin_vec->y + (dir_vec->y * actor->prop_def->radius);
    actor->pos.z = origin_vec->z + (dir_vec->z * actor->prop_def->radius);
    Vec3_ToPitchYawApprox(&actor->rot, dir_vec->x, dir_vec->y, dir_vec->z);
    actor->rot.x = -actor->rot.x;
}

void Gadget_SpawnDroppedItem(void *owner, s16 item_id) {
    PropActor *owner_actor = owner;
    PropActor *item = Actor_AllocAndInsertHead(0x34, (s32)(uintptr_t)(&owner_actor->pos), (s32)(uintptr_t)(&owner_actor->rot));

    if (item != NULL) {
        PickupState *state = item->extra_state;
        const GadgetItemDef *def = Player_GetGadgetItemDef((u16)item_id);

        item->actor_type = PLAYER_ACTOR_TYPE_PICKUP;
        state->item_category = PICKUP_CAT_GADGET;
        state->item_id = (u16)item_id;
        state->ammo_or_obj = 0U;
        state->vel.x = 0.0f;
        state->vel.y = 0.0f;
        state->vel.z = 0.0f;
        state->stage_flag_id = 0U;
        state->pickup_cooldown = 5U;
        state->respawn_flag = 0U;
        state->world_flag = 0U;
        state->floor_y = item->pos.y - 1.0f;
        item->sub_state = 0;
        ModelAsset_AttachToActor(item, (s32)(u16)def->icon_a, (s32)def->icon_b);
        item->scale = 0.015625f;
        Player_InsertIntoRoomList(item, owner_actor->room);
    }
}

void Gadget_GiveArmorBoost(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;

    state->max_armor = 100.0f;
    state->armor = 100.0f;
    Player_SetInventoryFlag(state, 0x1A, 1);
}

void Gadget_EquipWatchLaser(void) {
    Player_ExecuteWeaponCommand((OpaquePtr)(uintptr_t)(1), 1, 6);
}

void Gadget_EquipSlot2D(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x2D);
}

void Gadget_EquipSlot2E(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x2E);
}

void Gadget_EquipSlot2F(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x2F);
}

void Gadget_Slot2FStub(void) {
}

void Gadget_EquipSlot30(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x30);
}

void Gadget_Slot30Stub(void) {
}

void Gadget_UseTargetLockpick(u32 item_id, void *target, s32 *flag_out, s32 *state_out) {
    PropActor *target_actor = Player_GetInteractionTarget();
    s32 matched = 0;

    (void)item_id;
    (void)target;
    (void)flag_out;
    (void)state_out;
    if ((target_actor != NULL) && (target_actor->actor_type < 0x13U) && (target_actor->actor_type >= 0x11U) && (target_actor->sub_state == 0)) {
        const s32 *models = Player_GetLockpickModelTable();
        const s32 *banks = Player_GetLockpickBankTable();
        u32 packed = target_actor->prop_def->packed_model_id;

        if (((s32)((packed >> 4) & 0xFFFFU) == models[0]) && ((s32)(packed >> 20) == banks[0])) {
            SwitchPropState *sw_state = target_actor->extra_state;

            matched = 1;
            if ((sw_state->trigger_mask & 0x08000000U) != 0U) {
                target_actor->state_flags |= 0x08000000U;
            }
        }
    }
    if (matched == 0) {
        Gadget_ShowCannotUseMessage();
    }
}

void Gadget_UseCameraCapture(void) {
    PropActor *target_actor = Player_GetInteractionTarget();
    char msg_buf[256];
    s32 matched = 0;

    if ((target_actor != NULL) && (target_actor->prop_def != NULL) && (target_actor->actor_type == PLAYER_ACTOR_TYPE_CAMERA_TARGET) && (target_actor->sub_state == 0)) {
        u32 packed = target_actor->prop_def->packed_model_id;

        if (((packed & 0xFFFF0U) == 0x670U) && ((packed & 0xFFF00000U) == 0x02600000U)) {
            void *str_a = Text_GetStringPtr(0xF3, NULL);
            void *str_b = Text_GetStringPtr(0xFF, NULL);
            void *str_c = Text_GetStringPtr(0xFD, NULL);

            gOvl15_TickStage_Buffer_1[0] += 1U;
            sprintf(msg_buf, Player_GetFmtStr4110(), str_a, (s32)gOvl15_TickStage_Buffer_1[0], str_b, (s32)gOvl15_TickStage_Buffer_2[0], str_c);
            Hud_QueueTextMessage(0, Player_GetCameraSlot(0), Player_CharToU8Ptr(msg_buf), -1, -1, 1, 0, 0, 3, 0, 0);
            target_actor->sub_state = 1;
            Sfx_PlayUiSound(0x111);
            matched = 1;
        }
    }
    if (matched == 0) {
        Gadget_ShowCannotUseMessage();
    }
}

void Gadget_UseScannerDevice(void) {
    PropActor *target_actor = Player_GetInteractionTarget();
    PlayerCameraState *cam = Player_GetCameraSlot(0);
    char msg_buf[256];

    cam->cam_flags |= 0x40U;
    cam->cam_mode_142 = 2;
    if ((target_actor != NULL) && (target_actor->actor_type == PLAYER_ACTOR_TYPE_CAMERA_TARGET) && (target_actor->sub_state == 0)) {
        const s32 *models = Player_GetScannerModelTable();
        const s32 *banks = Player_GetScannerBankTable();
        u32 idx;

        for (idx = 0U; idx < 3U; idx++) {
            u32 packed = target_actor->prop_def->packed_model_id;

            if (((s32)((packed >> 4) & 0xFFFFU) == models[idx]) && ((s32)(packed >> 20) == banks[idx])) {
                void *str_a = Text_GetStringPtr(0xFA, NULL);
                void *str_b = Text_GetStringPtr(0xFF, NULL);
                void *str_c = Text_GetStringPtr(0xFE, NULL);

                gOvl15_TickStage_Buffer_4[0] += 1U;
                sprintf(msg_buf, Player_GetFmtStr4110(), str_a, (s32)gOvl15_TickStage_Buffer_4[0], str_b, (s32)gOvl15_TickStage_Buffer_3[0], str_c);
                target_actor->sub_state = 1;
                Hud_QueueTextMessage(0, Player_GetCameraSlot(0), Player_CharToU8Ptr(msg_buf), -1, -1, 1, 0, 0, 3, 0, 0);
            }
        }
    }
}

void Gadget_ScannerStub(void) {
}

void Gadget_EquipSlot31(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x31);
}

void Gadget_EquipSlot34(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x34);
}

void Gadget_UseKeycardReader(void) {
    PropActor *target_actor = Player_GetInteractionTarget();
    s32 matched = 0;

    if ((target_actor != NULL) && (target_actor->prop_def != NULL)) {
        const s32 *models = Player_GetKeycardModelTable();
        const s32 *banks = Player_GetKeycardBankTable();
        u32 packed = target_actor->prop_def->packed_model_id;

        if (((s32)((packed >> 4) & 0xFFFFU) == models[0]) && ((s32)(packed >> 20) == banks[0]) && (target_actor->actor_type == PLAYER_ACTOR_TYPE_SWITCH_CONSOLE) && (target_actor->weapon_state == 0)) {
            Sfx_PlayUiSound(0x12D);
            matched = 1;
            target_actor->state_flags |= 0x08000000U;
        }
    }
    if (matched == 0) {
        Gadget_ShowCannotUseMessage();
    }
}

void Gadget_EquipSlot32(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x32);
}

void Gadget_Slot32Stub(void) {
}

void Gadget_UsePhoneOrRemote(void) {
    PropActor *target_actor = Player_GetInteractionTarget();
    PropActor *player_actor = Player_GetPrimaryActor();
    PlayerState *player_state = player_actor->extra_state;

    if ((target_actor != NULL) && (target_actor->actor_type < 0x13U) && (target_actor->actor_type >= 0x11U)) {
        SwitchPropState *sw_state = target_actor->extra_state;

        if ((sw_state->trigger_mask & 0x08000000U) != 0U) {
            if ((Player_HasInventoryItem(player_state, 0xD) & 0xFF) != 0) {
                Sfx_PlayUiSound(0x12C);
                target_actor->state_flags |= 0x08000000U;
            } else {
                Hud_QueueTextMessage(0, Player_GetCameraSlot(0), Text_GetStringPtr(0x100, NULL), -1, -1, 1, 0, 0, 3, 0, 0);
            }
        }
    }
    if (((Player_HasInventoryItem(player_state, 0xC) & 0xFF) != 0) && (gAi_GrappleTargetActor != 0)) {
        PropActor *cur_target = Player_GetInteractionTarget();
        u16 actor_type = cur_target->actor_type;

        if (((actor_type == PLAYER_ACTOR_TYPE_GUARD) || (actor_type == PLAYER_ACTOR_TYPE_DEAD_GUARD)) && (cur_target->sub_state == 0x1D)) {
            PlayerGuardHitInfo *guard_info = cur_target->extra_state;

            if (guard_info->behavior_mode == 0x23U) {
                Player_SetInventoryFlag(player_state, 0xC, 1);
                Player_AddWeaponItem(player_state, 0xD, 0);
                gHud_QueueTextMessage_Counter += 1;
                Sfx_PlayUiSound(0x12B);
                Hud_QueueTextMessage(0, Player_GetCameraSlot(0), Text_GetStringPtr(0xB0, NULL), -1, -1, 1, 0, 0, 3, 0, 0);
            }
        }
    }
}

void Gadget_FireGrappleOrDart(void *player, void *unused_arg, f32 *target_pos) {
    PropActor *player_actor = player;
    PropActor *target_actor = Player_GetInteractionTarget();
    PropActor *guard_actor = Player_GetActiveGuardTarget();

    (void)unused_arg;
    Vfx_SpawnBillboard(player_actor->room, target_pos, NULL, NULL, 1.0f, 1.0f, 0xA, 0x1BU, 0x22U, 0xFFFF0080U, 0x78748010U);
    if (target_actor != NULL) {
        u16 actor_type = target_actor->actor_type;
        s32 is_destructible = (actor_type == PLAYER_ACTOR_TYPE_SWITCH_ALT_B) || (actor_type == PLAYER_ACTOR_TYPE_SWITCH_ALT_A) || (actor_type == PLAYER_ACTOR_TYPE_DESTRUCTIBLE_PROP);

        if (actor_type == PLAYER_ACTOR_TYPE_SWITCH_CONSOLE) {
            SwitchPropState *sw_state = target_actor->extra_state;

            if ((sw_state->trigger_mask & 2U) != 0U) {
                target_actor->weapon_state += 1;
                if (target_actor->weapon_state == 5) {
                    target_actor->weapon_state = 6;
                    target_actor->state_flags |= 2U;
                    Player_PlaySfxAtVec3(0x117, (const Vec3f *)target_pos);
                }
            }
        }
        if (is_destructible != 0) {
            if (gAi_ApplyCollisionStep_State == 0x1D) {
                SwitchPropState *sw_state = target_actor->extra_state;

                if (sw_state->target_flag != 0U) {
                    Player_SetStageFlag(sw_state->target_flag, 0U);
                }
            }
            target_actor->actor_type = PLAYER_ACTOR_TYPE_CAMERA_TARGET;
            Vfx_SpawnSteamVent(target_pos, 0xF);
        }
    }
    if ((guard_actor != NULL) && (guard_actor->actor_type == PLAYER_ACTOR_TYPE_GUARD) && (guard_actor->sub_state != 0x2D)) {
        PlayerGuardHitInfo *guard_info = guard_actor->extra_state;
        PlayerState *player_state = player_actor->extra_state;
        PropActor *primary_actor = Player_GetPrimaryActor();
        const PlayerWeaponConfig *wpn_cfg = Player_GetWeaponConfig(player_actor->rig->primary_weapon);
        u32 zone_bits;

        guard_info->hit_origin = primary_actor->pos;
        guard_info->armor += wpn_cfg->move_speed_mult;
        guard_info->health = (f32)(u8)wpn_cfg->base_weapon_id;
        guard_info->flags_68 = (u32)player_state->hit_origin.x;
        if (guard_info->armor < 0.0f) {
            guard_info->armor = 0.0f;
        }
        zone_bits = (guard_info->hit_zone_flags >> 21) & 0xFU;
        if ((zone_bits >= 2U) && (zone_bits < 4U)) {
            guard_info->armor += 4.0f;
        }
        guard_actor->state_flags |= 2U;
    }
}

void Gadget_ActivateTargetSwitch(void) {
    PropActor *target_actor = Player_GetInteractionTarget();
    s32 activated = 0;

    if ((target_actor != NULL) && (target_actor->actor_type == PLAYER_ACTOR_TYPE_TARGET_SWITCH)) {
        activated = 1;
        target_actor->state_flags |= 0x08000000U;
    }
    if (activated == 0) {
        Gadget_ShowCannotUseMessage();
    }
}

void Gadget_EquipSlot33(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x33);
}

void Gadget_UseDecryptor(void) {
    PropActor *target_actor = Player_GetInteractionTarget();
    s32 matched = 0;

    if ((target_actor != NULL) && (target_actor->prop_def != NULL)) {
        const s32 *models = Player_GetDecryptorModelTable();
        const s32 *banks = Player_GetDecryptorBankTable();
        const s32 *msgs_a = Player_GetDecryptorMsgATable();
        const s32 *msgs_b = Player_GetDecryptorMsgBTable();
        u32 idx;

        for (idx = 0U; idx < 2U; idx++) {
            u32 packed = target_actor->prop_def->packed_model_id;

            if (((s32)((packed >> 4) & 0xFFFFU) == models[idx]) && ((s32)(packed >> 20) == banks[idx]) && (target_actor->actor_type == PLAYER_ACTOR_TYPE_SWITCH_CONSOLE)) {
                if (target_actor->weapon_state == 0) {
                    target_actor->weapon_state = 1;
                    Sfx_PlayUiSound(0x110);
                    Hud_QueueTextMessage(0, Player_GetCameraSlot(0), Text_GetStringPtr((u16)msgs_a[idx], NULL), -1, -1, 1, 0, 0, 3, 0, 0);
                    matched = 1;
                    target_actor->state_flags |= 0x08000000U;
                } else {
                    Hud_QueueTextMessage(0, Player_GetCameraSlot(0), Text_GetStringPtr((u16)msgs_b[idx], NULL), -1, -1, 1, 0, 0, 3, 0, 0);
                    matched = 1;
                }
            }
        }
    }
    if (matched == 0) {
        Gadget_ShowCannotUseMessage();
    }
}

void Gadget_EquipSlot2A(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x2A);
}

void Gadget_UseNightVision(void *player) {
    PropActor *player_actor = player;

    Player_SetInventoryFlag(player_actor->extra_state, 3, 1);
    if ((gAi_ApplyCollisionStep_State == 2) && (gGadget_UseNightVision_Buffer[0] == 0)) {
        if (gPlayer_HudNightVisionFlag_2[0] == 0) {
            Hud_ShowObjectiveStatus(NULL, Player_ConstPtrToVoidPtr(Player_GetObjectiveDefC4()), 1);
        }
        Player_SetHudNightVisionFlag();
    }
    Player_ExecuteWeaponCommand(player_actor, 0, 0x2B);
}

void Gadget_DropExplosiveCharge(void *owner) {
    PropActor *actor = owner;

    Gadget_ComputeDropPosition(actor, Player_Vec3AsF32Ptr(&actor->vel), Player_Vec3AsF32Ptr(&actor->pos));
    Gadget_SpawnDroppedItem(actor, 3);
}

void Gadget_EquipSlot2B(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x2B);
}

void Gadget_DetonateCharge(void *charge_entity, f32 *pos) {
    PropActor *actor = charge_entity;

    Surface_ApplyHitImpact(Player_GetChargeImpactActor(), Player_GetChargeImpactDamage(), Player_GetChargeImpactRadius(), actor, pos, 0x04000000, (OpaquePtr)(uintptr_t)(0x7D000));
    Vfx_SpawnBillboard(actor->room, pos, &actor->rot, NULL, 0.75f, 1.09f, 0x1D, 0xFBU, 0x22U, 0xFFFF00FFU, 0x80808010U);
    Camera_ApplyExplosionShake(pos, 0.0020000001f);
    Player_PlayExplosionSfxAtVec3((const Vec3f *)pos);
}

void Gadget_DetonateAllCharges(void *owner) {
    PropActor *cursor = Player_GetGlobalActorListHead();
    s32 detonated = 0;

    while (cursor != NULL) {
        if (cursor->actor_type == PLAYER_ACTOR_TYPE_PICKUP) {
            PickupState *state = cursor->extra_state;
            u16 flag_idx = state->stage_flag_id;

            if (((flag_idx == 0U) || (Player_GetStageFlag(flag_idx) != 0U)) && (state->item_category == PICKUP_CAT_GADGET) && (state->item_id == 3U)) {
                Player_NotifyRoomRadius(cursor->room, 2, 0x10000, &cursor->pos, 0.0f, (s32)state->item_category);
                Gadget_DetonateCharge(cursor, Player_Vec3AsF32Ptr(&cursor->pos));
                detonated = 1;
                cursor->state_flags |= 1U;
                if (owner != NULL) {
                    Player_SwitchNextWeapon(owner, 1);
                }
            }
        }
        cursor = cursor->next_global;
    }
    if (detonated == 0) {
        Gadget_ShowCannotUseMessage();
    }
}

void Gadget_UseRemoteTrigger(void) {
    PropActor *target_actor = Player_GetInteractionTarget();
    s32 matched = 0;

    if ((target_actor != NULL) && (target_actor->prop_def != NULL)) {
        const s32 *models = Player_GetRemoteTriggerModelTable();
        const s32 *banks = Player_GetRemoteTriggerBankTable();
        u32 packed = target_actor->prop_def->packed_model_id;

        if (((s32)((packed >> 4) & 0xFFFFU) == models[0]) && ((s32)(packed >> 20) == banks[0]) && (target_actor->actor_type == PLAYER_ACTOR_TYPE_SWITCH_CONSOLE) && (target_actor->weapon_state == 0)) {
            target_actor->weapon_state = 1;
            target_actor->state_flags |= 0x08000000U;
            Sfx_PlayUiSound(0x1D2);
            matched = 1;
            Player_SwitchNextWeapon(Player_GetPrimaryActor(), 1);
        }
    }
    if (matched == 0) {
        Gadget_ShowCannotUseMessage();
    }
}

void Gadget_EquipSlot28(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x28);
}

void Gadget_EquipSlot35(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x35);
}

void Gadget_EmitAlertPulse(void *entity) {
    PropActor *actor = entity;

    Player_NotifyRoomRadius(actor->room, 0, 0x800, &actor->pos, 3.0f, 1);
}

void Gadget_Slot35Stub(void) {
}

void Gadget_EquipSlot36(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x36);
}

void Gadget_UseWatchLaserOnTarget(void) {
    PropActor *target_actor = Player_GetInteractionTarget();
    s32 matched = 0;

    if ((target_actor != NULL) && (target_actor->actor_type < 0x13U) && (target_actor->actor_type >= 0x11U)) {
        matched = 1;
        if (target_actor->weapon_state == 0) {
            SwitchPropState *sw_state = target_actor->extra_state;

            target_actor->weapon_state = 1;
            if ((sw_state->trigger_mask & 0x08000000U) != 0U) {
                target_actor->state_flags |= 0x08000000U;
                Sfx_PlayUiSound(0x12E);
                Hud_QueueTextMessage(0, Player_GetCameraSlot(0), Text_GetStringPtr(0x160, NULL), -1, -1, 1, 0, 0, 3, 0, 0);
            }
        }
    }
    if (matched == 0) {
        Gadget_ShowCannotUseMessage();
    }
}

void Gadget_EquipSlot29(void) {
    Player_ExecuteWeaponCommand(NULL, 0, 0x29);
}

void Gadget_CyclePrimarySlot(void *player) {
    PropActor *player_actor = player;

    Player_CycleWeaponForward(player_actor->extra_state);
}

void Gadget_CycleSecondarySlot(void *player) {
    PropActor *player_actor = player;

    Player_CycleWeaponBackward(player_actor->extra_state);
}
