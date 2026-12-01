/* Modular unit player/player_actions_ops: Player_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void Player_Update(void *player) {
    PropActor *actor = player;
    PlayerState *state = actor->extra_state;
    PlayerRig *rig = actor->rig;
    s8 player_idx = state->player_index;
    PlayerInputConfigEntry *input_cfg = Player_GetInputConfig((s32)player_idx);
    u16 prev_flags;
    u16 aim_active;
    f32 prev_zoom_fov;
    f32 zoom_input;
    f32 zoom_step_factor = 1.0f;
    f32 zoom_diff = 0.0f;
    f32 turn_rate = 0.0f;

    if ((actor->weapon_state == 2) || (actor->weapon_state == 5)) {
        rig->rig_flags |= 1U;
        state->target_zoom_scale = 1.0f;
    } else if (input_cfg->auto_aim == 0U) {
        rig->rig_flags &= (u16)~1U;
        if (Stats_GetCounterA((s32)player_idx, 0x18) != 0) {
            rig->rig_flags |= 1U;
        }
    } else if (Stats_GetCounterC((s32)player_idx, 0x18) != 0) {
        rig->rig_flags ^= 1U;
    }

    prev_flags = rig->rig_flags;
    aim_active = prev_flags & 1U;
    if ((u32)aim_active != ((u32)(prev_flags >> 1U) & 1U)) {
        rig->rig_flags = prev_flags ^ 2U;
        if (aim_active != 0U) {
            Player_UpdateWeaponScale(actor);
            state->stop_bob_flag = 0U;
            TwineVisualComponent_ResetMotionMetrics(actor);
            Player_ResetMovementDelta(actor);
            if (actor->weapon_state == 0) {
                Anim_StartActorClip(actor, 0x159);
            }
        } else {
            Player_StopWeaponLoopSound(actor);
        }
    }

    if ((Stats_GetCounterC((s32)player_idx, 0x10) != 0) && (state->viewmodel_gun->sub_state == 0)) {
        s8 weapon_id = rig->primary_weapon;
        const PlayerWeaponConfig *cfg = Player_GetWeaponConfig(weapon_id);
        s8 dual_off = cfg->dual_offset;

        if (dual_off != 0) {
            s8 next_weapon = (s8)(weapon_id + dual_off);
            s16 base_off = 0;
            u16 equip_anim;

            rig->primary_weapon = next_weapon;
            while ((Player_GetWeaponConfig((s32)next_weapon - base_off)->flags & 0x8000U) == 0U) {
                base_off += 1;
            }
            state->weapons[(s32)next_weapon - base_off].dual_variant = (u8)base_off;
            Anim_SetActorAnimProfile(actor, rig->primary_weapon);
            Player_PlayViewmodelEquipAnim(actor);
            rig->equipped_weapon = rig->primary_weapon;
            equip_anim = Player_GetWeaponConfig(rig->primary_weapon)->equip_anim_id;
            if (equip_anim != 0U) {
                TwineSessionRecord_ResetAndUpdate(state->viewmodel_gun);
                state->viewmodel_gun->sub_state = 6;
            }
            Player_UpdateWeaponScale(actor);
            if ((Player_GetWeaponConfig(rig->primary_weapon)->behavior_flags & 4U) != 0U) {
                Sfx_PlayUiSound(0x1DF);
            }
            if ((u32)((u8)rig->primary_weapon - 4U) >= 2U) {
                Sfx_PlayUiSound(0x11D);
            }
        } else if (cfg->fire_mode_count != 1U) {
            PlayerWeaponSlot *slot = &state->weapons[weapon_id];
            slot->alt_mode = (u8)(slot->alt_mode + 1U);
            if (slot->alt_mode == cfg->fire_mode_count) {
                slot->alt_mode = 0U;
            }
            Sfx_PlayUiSound(0x11D);
        }
    }

    if ((Player_HasInventoryItem(state, 0x15) & 0xFF) != 0) {
        if (Stats_GetCounterC((s32)player_idx, 0x11) != 0) {
            Player_CycleWeaponForward(state);
        }
    } else if (((Player_HasInventoryItem(state, 0x1B) & 0xFF) != 0) && (Stats_GetCounterC((s32)player_idx, 0x11) != 0)) {
        Player_CycleWeaponBackward(state);
    }

    if ((actor->weapon_state != 5) && (actor->weapon_state != 7)) {
        if (Stats_GetCounterC((s32)player_idx, 0xF) != 0) {
            Player_AutoSelectBestWeapon(actor);
        }
        if (Stats_GetCounterC((s32)player_idx, 0x14) != 0) {
            Player_SwitchNextWeapon(actor, 0);
        }
        if (Stats_GetCounterC((s32)player_idx, 0x13) != 0) {
            Player_SwitchPreviousWeapon(actor);
        }
    }

    prev_zoom_fov = state->zoom_fov_scale;
    zoom_input = 0.0f;
    if (((rig->rig_flags & 1U) != 0U) && (actor->weapon_state != 2) && (actor->weapon_state != 5)) {
        zoom_input = Stats_ComputeAccuracyRatio((s32)player_idx, 0x19, 0x1A);
    }

    if (zoom_input != 0.0f) {
        zoom_diff = zoom_input;
        zoom_step_factor = (zoom_input > 0.0f) ? 0.952381f : 1.05f;
        state->target_zoom_scale *= zoom_step_factor;
    } else {
        zoom_diff = state->zoom_fov_scale - state->target_zoom_scale;
        zoom_step_factor = (zoom_diff > 0.0f) ? 0.7692308f : 1.3f;
        if (state->loop_voice_b != -1) {
            Sfx_StopVoiceAndUnregister(state->loop_voice_b);
            state->loop_voice_b = -1;
        }
    }

    if (state->max_zoom_scale < state->target_zoom_scale) {
        state->target_zoom_scale = state->max_zoom_scale;
    }
    if (state->target_zoom_scale < 1.0f) {
        state->target_zoom_scale = 1.0f;
    } else if (state->target_zoom_scale > 10.0f) {
        state->target_zoom_scale = 10.0f;
    }

    if (zoom_diff != 0.0f) {
        f32 scaled_zoom = state->zoom_fov_scale * zoom_step_factor;
        state->zoom_fov_scale = scaled_zoom;
        if ((zoom_diff < 0.0f) ? (state->target_zoom_scale < scaled_zoom) : (scaled_zoom < state->target_zoom_scale)) {
            state->zoom_fov_scale = state->target_zoom_scale;
        }
    }

    if (zoom_input != 0.0f) {
        state->target_zoom_scale = state->zoom_fov_scale;
        state->weapons[rig->primary_weapon].zoom_scale = state->zoom_fov_scale;
        if (state->zoom_fov_scale != prev_zoom_fov) {
            if (Stats_GetCounterC((s32)player_idx, 0x19) != 0) {
                if (state->loop_voice_b != -1) {
                    Sfx_StopVoiceAndUnregister(state->loop_voice_b);
                }
                state->loop_voice_b = Player_PlayUiSfx(0x127);
            } else if (Stats_GetCounterC((s32)player_idx, 0x1A) != 0) {
                if (state->loop_voice_b != -1) {
                    Sfx_StopVoiceAndUnregister(state->loop_voice_b);
                }
                state->loop_voice_b = Player_PlayUiSfx(0x128);
            }
        }
    }

    if ((rig->rig_flags & 1U) == 0U) {
        if (input_cfg->show_crosshair != 0U) {
            if (state->crosshair_elem == NULL) {
                state->crosshair_elem = OverlayPool_PopFreeNode();
                ListNode_InsertBefore(state->crosshair_elem, Player_GetCameraSlot((s32)player_idx));
            }
            if (state->crosshair_elem != NULL) {
                u32 rgba;

                switch ((CrosshairColorId)state->crosshair_color_idx) {
                case CROSSHAIR_COLOR_GREEN_TINT:
                    rgba = 0x3FFF3FFFU;
                    break;
                case CROSSHAIR_COLOR_BLUE_TINT:
                    rgba = 0x3F3FFFFFU;
                    break;
                case CROSSHAIR_COLOR_RED:
                default:
                    rgba = 0xFF0000FFU;
                    break;
                }
                state->crosshair_elem->color_rgba = rgba;
                state->crosshair_elem->anim_bits = (u8)((state->crosshair_elem->anim_bits & ~0xFCU) | 0x10U);
                TwineAnimObject_ApplyBankEntry(state->crosshair_elem, 0x1F, 0x1B);
                state->crosshair_elem->flags_1E = 6U;
            }
        } else {
            TwineListNode_UnlinkAndNotify(state->crosshair_elem);
            state->crosshair_elem = NULL;
        }
    } else {
        if (state->crosshair_elem == NULL) {
            state->crosshair_elem = OverlayPool_PopFreeNode();
            ListNode_InsertBefore(state->crosshair_elem, Player_GetCameraSlot((s32)player_idx));
        }
        if (state->crosshair_elem != NULL) {
            u32 rgba;
            s32 crosshair_entry;

            switch ((CrosshairColorId)state->crosshair_color_idx) {
            case CROSSHAIR_COLOR_GREEN_TINT:
                rgba = 0x3FFF3FFFU;
                break;
            case CROSSHAIR_COLOR_BLUE_TINT:
                rgba = 0x3F3FFFFFU;
                break;
            case CROSSHAIR_COLOR_RED:
            default:
                rgba = 0xFF0000FFU;
                break;
            }
            state->crosshair_elem->color_rgba = rgba;
            state->crosshair_elem->anim_bits = (u8)((state->crosshair_elem->anim_bits & ~0xFCU) | 0x10U);
            crosshair_entry = ((gStageMenu_BootConfig != 0) && (gHud_QueueTextMessage_State_2 >= 2)) ? 0x2A : 0x18;
            TwineAnimObject_ApplyBankEntry(state->crosshair_elem, crosshair_entry, 0x1B);
            state->crosshair_elem->flags_1E = 6U;
        }
    }

    if ((rig->rig_flags & 1U) != 0U) {
        f32 aim_x = Stats_ComputeAccuracyRatio((s32)player_idx, 6, 7);
        f32 aim_y = Stats_ComputeAccuracyRatio((s32)player_idx, 8, 9);
        f32 clamped_x;
        f32 clamped_y;
        f32 deadzone_x = 0.0f;
        f32 deadzone_y = 0.0f;
        f32 look_target_x;
        f32 look_target_y;
        f32 turn_step;
        f32 pitch_step;

        if (input_cfg->invert_look_y != 0U) {
            aim_y = -aim_y;
        }
        clamped_x = aim_x * 0.5625f;
        clamped_y = aim_y * 0.6666667f;

        if ((clamped_x <= 0.0002f) && (clamped_x >= -0.0002f)) {
            state->aim_stick_x = (clamped_x - state->aim_stick_x) + state->aim_stick_x;
            if (Math_Fabsf(state->aim_stick_x) < 0.01f) {
                state->aim_stick_x = 0.0f;
            }
        } else {
            state->aim_stick_x += (clamped_x - state->aim_stick_x) * 0.5f;
        }
        if (state->aim_stick_x < -0.5625f) {
            state->aim_stick_x = -0.5625f;
        } else if (state->aim_stick_x > 0.5625f) {
            state->aim_stick_x = 0.5625f;
        }

        if ((clamped_y <= 0.0002f) && (clamped_y >= -0.0002f)) {
            state->aim_stick_y = (clamped_y - state->aim_stick_y) + state->aim_stick_y;
            if (Math_Fabsf(state->aim_stick_y) < 0.01f) {
                state->aim_stick_y = 0.0f;
            }
        } else {
            state->aim_stick_y += (clamped_y - state->aim_stick_y) * 0.5f;
        }
        if (state->aim_stick_y < -0.6666667f) {
            state->aim_stick_y = -0.6666667f;
        } else if (state->aim_stick_y > 0.6666667f) {
            state->aim_stick_y = 0.6666667f;
        }

        if (state->aim_stick_x < -0.37f) {
            deadzone_x = state->aim_stick_x + 0.37f;
        } else if (state->aim_stick_x > 0.37f) {
            deadzone_x = state->aim_stick_x - 0.37f;
        }
        if (state->aim_stick_y < -0.5f) {
            deadzone_y = state->aim_stick_y + 0.5f;
        } else if (state->aim_stick_y > 0.5f) {
            deadzone_y = state->aim_stick_y - 0.5f;
        }

        look_target_x = deadzone_x * 0.47f;
        look_target_y = deadzone_y * 0.34f;
        if ((look_target_x <= 0.0002f) && (look_target_x >= -0.0002f)) {
            state->look_delta_x += (look_target_x - state->look_delta_x) * 0.48f;
            if (Math_Fabsf(state->look_delta_x) < 0.01f) {
                state->look_delta_x = 0.0f;
            }
        } else {
            state->look_delta_x += (look_target_x - state->look_delta_x) * 0.08f;
        }
        if (state->look_delta_x < -0.47f) {
            state->look_delta_x = -0.47f;
        } else if (state->look_delta_x > 0.47f) {
            state->look_delta_x = 0.47f;
        }

        if ((look_target_y <= 0.0002f) && (look_target_y >= -0.0002f)) {
            state->look_delta_y += (look_target_y - state->look_delta_y) * 0.42000002f;
            if (Math_Fabsf(state->look_delta_y) < 0.01f) {
                state->look_delta_y = 0.0f;
            }
        } else {
            state->look_delta_y += (look_target_y - state->look_delta_y) * 0.07f;
        }
        if (state->look_delta_y < -0.34f) {
            state->look_delta_y = -0.34f;
        } else if (state->look_delta_y > 0.34f) {
            state->look_delta_y = 0.34f;
        }

        turn_step = state->look_delta_x / state->zoom_fov_scale;
        pitch_step = state->look_delta_y / state->zoom_fov_scale;
        if (gAi_ExecuteWeaponShot_Buffer[0] == 0U) {
            turn_step *= 0.4f;
            pitch_step *= 0.7f;
        }
        state->look_pitch += pitch_step;
        gPlayer_UpdatePhysicsAndCamera_Value -= turn_step * 1024.0f;
    } else {
        if (input_cfg->aim_mode != 0U) {
            f32 pitch_in = Stats_ComputeAccuracyRatio((s32)player_idx, 8, 9);
            f32 interp = ((pitch_in <= 0.0002f) && (pitch_in >= -0.0002f)) ? 0.4f : 0.1f;
            f32 next_pitch = state->hit_origin.z + ((pitch_in - state->hit_origin.z) * interp);

            if (next_pitch < -1.0f) {
                next_pitch = -1.0f;
            } else if (next_pitch > 1.0f) {
                next_pitch = 1.0f;
            }
            state->hit_origin.z = next_pitch;
            turn_rate = next_pitch;
            if ((turn_rate > 0.0002f) || (turn_rate < -0.0002f)) {
                f32 scaled_pitch = (input_cfg->invert_look_y != 0U) ? -turn_rate : turn_rate;
                scaled_pitch *= 0.048f;
                if (gAi_ExecuteWeaponShot_Buffer[0] == 0U) {
                    scaled_pitch *= 0.6f;
                }
                state->look_pitch += scaled_pitch;
            }
        }
        if (((turn_rate <= 0.0002f) && (turn_rate >= -0.0002f)) && ((u32)((u16)actor->weapon_state - 4U) >= 2U)) {
            f32 c_pitch = Stats_ComputeAccuracyRatio((s32)player_idx, 0xA, 0xB);
            f32 interp = ((c_pitch <= 0.0002f) && (c_pitch >= -0.0002f)) ? 0.4f : 0.1f;
            f32 next_pitch = state->hit_origin.z + ((c_pitch - state->hit_origin.z) * interp);

            if (next_pitch < -1.0f) {
                next_pitch = -1.0f;
            } else if (next_pitch > 1.0f) {
                next_pitch = 1.0f;
            }
            state->hit_origin.z = next_pitch;
            turn_rate = next_pitch;
            if ((turn_rate > 0.0002f) || (turn_rate < -0.0002f)) {
                f32 scaled_pitch = (input_cfg->invert_look_y != 0U) ? -turn_rate : turn_rate;
                state->stop_bob_flag = 1U;
                state->look_pitch += scaled_pitch * 0.04f;
            }
        }
    }

    if (actor->weapon_state == 2) {
        if ((turn_rate <= 0.0002f) && (turn_rate >= -0.0002f)) {
            if (state->look_pitch < 0.0f) {
                state->look_pitch += 0.02f;
                if (state->look_pitch > 0.0f) {
                    state->look_pitch = 0.0f;
                }
            } else {
                state->look_pitch -= 0.02f;
                if (state->look_pitch < 0.0f) {
                    state->look_pitch = 0.0f;
                }
            }
        }
        if (state->look_pitch < -0.3f) {
            state->look_pitch = -0.3f;
        } else if (state->look_pitch > 0.3f) {
            state->look_pitch = 0.3f;
        }
    } else if (actor->weapon_state == 5) {
        s32 mount_base = (s32)Player_GetMountState(state->mount_or_turret)->base_yaw;
        f32 yaw_diff = (f32)((((s32)actor->rot.y - mount_base) << 20) >> 20);

        if (yaw_diff < -358.54425f) {
            actor->rot.y = (f32)mount_base - 358.54425f;
        } else if (yaw_diff > 358.54425f) {
            actor->rot.y = (f32)mount_base + 358.54425f;
        }
        if (state->look_pitch < -0.3f) {
            state->look_pitch = -0.3f;
        } else if (state->look_pitch > 0.3f) {
            state->look_pitch = 0.3f;
        }
        gPlayer_UpdatePhysicsAndCamera_Value = 0.0f;
    } else {
        if (state->look_pitch < -1.0f) {
            state->look_pitch = -1.0f;
        } else if (state->look_pitch > 1.0f) {
            state->look_pitch = 1.0f;
        }
    }

    Player_UpdateMovementSpeed(actor);
}
