/* Modular unit overlays/ovl11_turncoat: Ovl11_Mission_TickStage, Ovl11_Mission_TriggerAlertDoor, Ovl11_Mission_NoopCallback and helpers. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"

void Ovl11_Mission_TickStage(void) {
    if ((gOvl11_TickStage_Flag_1 == 0) && (gOvl10_TickStage_Ptr_1 != 0)) {
        gOvl11_TickStage_Flag_1 = 1;
        MissionState_CompleteObjective(1);
        Ovl_CutscenePlayIntroFromMenu(0x30);
    }
    if ((gOvl11_TickStage_Flag_2 == 0) && (MissionState_GetObjectiveState(2, 0) == 1)) {
        gOvl11_TickStage_Flag_2 = 1;
        MissionState_CompleteObjective(0x19);
        gOvl11_TickStage_Buffer_2[0] = 1;
    }
    if ((gOvl11_TickStage_Flag_3 == 0) && (gOvl11_TickStage_Buffer_1[0] != 0)) {
        gOvl11_TickStage_Flag_3 = 1;
        MissionState_CompleteObjective(5);
    }
}

s32 Ovl11_Mission_TriggerAlertDoor(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    s16 state = self->main_state;

    if ((state >= OVL_LATE_STATE_TRIGGER_21) && ((state < OVL_LATE_STATE_DIFFICULTY_TRIGGER - 4) || (state == OVL_LATE_STATE_TRIGGER_26))) {
        MissionState_CompleteObjective(0xD);
    }
    return 0;
}

s32 Ovl11_Mission_NoopCallback(void) {
    return 0;
}

s32 Ovl11_Mission_UpdateReactorValve(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    s16 state = self->main_state;
    u32 flags = self->state_flags;

    if ((state >= OVL_LATE_STATE_TRIGGER_21) && ((state <= OVL_LATE_STATE_TRIGGER_22) || (state == OVL_LATE_STATE_TRIGGER_26))) {
        if ((flags & 0x040001E2U) && !(flags & 0x20000000U) && (ext->guard_flags & 0x1000U)) {
            MissionState_CompleteObjective(0xE);
        }
    }
    return 0;
}

s32 Ovl11_Mission_SpawnGunship(void * pos, void * rot, s16 gunship_type) {
    OvlSpawnPointDesc * desc = Ovl_SpawnDesc(pos);
    Vec3f rotor_origin = *Ovl_GunshipRotorOrigin();
    OvlLateActor * actor = Ovl_AllocActor(0xB8, NULL, NULL);
    OvlGunshipData * data;
    OvlPathNode * first_node;
    OvlParticleSlot * main_rotor;
    OvlParticleSlot * tail_rotor;
    OvlLateActor * anchor;
    u8 * health_table = Ovl_Stage11ByteTable(&gOvl11_SpawnGunship_Block);

    if (actor != NULL) {
        data = Ovl_GunshipData(actor);
        data->start_flag_idx = (u8)desc->param_2c;
        data->trigger_point_idx = desc->param_2e;
        data->spline.points = Ovl_PathNodes(rot);
        data->spline.point_count = gunship_type;
        data->spline.point_index = 0;
        data->spline.progress = 0.0f;
        data->spline.speed = 0.01f;
        data->end_flag_idx = (u8)desc->param_30;
        if (desc->duration == 0) {
            desc->duration = 0xF0U;
        }
        data->spline_step = 1.0f / (f32)desc->duration;
        Path_EvaluateSplinePoint(&data->spline, 0, 0.0f);
        actor->actor_type = OVL_LATE_TYPE_SPLINE_VEHICLE;
        actor->main_state = OVL_LATE_STATE_IDLE;
        actor->sub_state = 0;

        first_node = data->spline.points;
        actor->prev_pos = first_node->pos;
        actor->pos = actor->prev_pos;
        actor->prev_rot = first_node->rot;
        actor->rot = actor->prev_rot;

        actor->actor_type = OVL_LATE_TYPE_GUNSHIP;
        ModelAsset_AttachToActor(actor, 3, 0x115);
        actor->render_flags |= 0x600U;
        actor->phys_flags |= 0x20000U;

        main_rotor = Ovl_AllocParticleSlot();
        data->main_rotor = main_rotor;
        ModelAsset_SetVisualEntry(main_rotor, 0, 0x115);
        main_rotor->offset.x = -3.382919f;
        main_rotor->offset.y = 1.755331f;
        main_rotor->offset.z = 0.0f;
        main_rotor->visual_flags = 0;
        ListNode_InsertBeforeOffset8(main_rotor, actor);

        tail_rotor = Ovl_AllocParticleSlot();
        data->tail_rotor = tail_rotor;
        ModelAsset_SetVisualEntry(tail_rotor, 1, 0x115);
        tail_rotor->offset.x = 7.150815f;
        tail_rotor->offset.y = 0.1297463f;
        tail_rotor->offset.z = -0.35464f;
        tail_rotor->visual_flags = 0;
        ListNode_InsertBeforeOffset8(tail_rotor, actor);

        anchor = Ovl_AllocActor(0, NULL, NULL);
        data->rotor_anchor = anchor;
        if (anchor != NULL) {
            ModelAsset_AttachToActor(anchor, 2, 0x115);
            anchor->actor_type = OVL_LATE_TYPE_ROTOR_ANCHOR;
            anchor->prev_pos = rotor_origin;
            anchor->pos = anchor->prev_pos;
            anchor->prev_rot = rotor_origin;
            anchor->rot = anchor->prev_rot;
            anchor->phys_flags |= 0x20000U;
        }

        data->main_sfx.sound_id = 0x1B4U;
        data->main_sfx.alpha = 0xFFU;
        data->main_sfx.loop_param_c = 0U;
        data->main_sfx.loop_param_a = 0U;
        data->main_sfx.loop_param_b = 0U;
        data->main_sfx.active = 1U;
        data->main_sfx.volume = (f32)gOvl11_SpawnGunship_State_1;
        data->main_sfx.voice_handle = -1;
        data->chase_target_active = 0;
        data->aim_actor = NULL;
        data->aim_pos.x = 0.0f;
        data->aim_pos.y = 0.0f;
        data->aim_pos.z = 0.0f;
        data->track_mode = OVL_GUNSHIP_TRACK_SCAN;
        data->barrel_spin = 0.0f;
        data->burst_active = 0;
        data->burst_cooldown = 0;
        data->rocket_phase = OVL_ROCKET_PHASE_WAIT_NEXT;
        data->rocket_timer = 0;
        data->damage_cooldown = 0;
        data->main_sfx.ref_dist = 1000.0f;
        data->main_sfx.max_dist = 1000.0f;
        data->main_sfx.pitch = (f32)gOvl11_SpawnGunship_State_2;
        actor->health = (f32)health_table[Ovl_GetDifficulty()];
    }
    return 0;
}

void Ovl11_Mission_FireGunshipCannon(void * gunship_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(gunship_actor);
    Vec3f spawn_pos;
    Vec3f spark_vel;

    spawn_pos = actor->pos;
    Vec3_AddRandomJitter(&spawn_pos, 1.0f, 0.5f);
    spark_vel.x = 0.0f;
    spark_vel.y = 0.0f;
    spark_vel.z = 0.0f;
    Vec3_AddRandomJitter(&spark_vel, 0.02f, 0.01f);
    Vfx_SpawnBillboard(actor->room, &spawn_pos.x, &actor->rot, &spark_vel.x, 0.75f, 1.015f, 0x1A, 0xFB, 0x54, 0xFFU, 0x80808008U);
}

void Ovl11_Mission_UpdateGunship(void * gunship_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(gunship_actor);
    OvlGunshipData * data = Ovl_GunshipData(actor);
    u8 * mission_flags = Ovl_MissionFlags();
    u8 * health_table = Ovl_Stage11ByteTable(&gOvl11_SpawnGunship_Block);
    u8 * burst_count_table = Ovl_Stage11ByteTable(&gOvl11_UpdateGunship_Block_1);
    u8 * burst_cd_table = Ovl_Stage11ByteTable(&gOvl11_UpdateGunship_Block_2);
    u8 * rocket_cd_table = Ovl_Stage11ByteTable(&gOvl11_UpdateGunship_Block_3);
    f32 spin_accel;
    f32 next_spin;
    f32 damage_scale;
    s32 can_start;
    u8 diff = Ovl_GetDifficulty();
    u8 fire_enabled;

    switch (actor->main_state) {
    case OVL_LATE_STATE_IDLE:
        if (data->start_flag_idx == 0) {
            can_start = 1;
        } else {
            can_start = (mission_flags[data->start_flag_idx] == 1);
        }
        if (can_start != 0) {
            Ovl_AssignActorToDefaultRoom(actor);
            actor->main_state = OVL_LATE_STATE_ACTIVE;
        }
        return;

    case OVL_LATE_STATE_ACTIVE:
        if (data->spline.point_index >= (data->spline.point_count - 4)) {
            if (data->start_flag_idx == 0x10) {
                data->spline.point_index = 0;
                data->spline.progress = 0.0f;
                data->spline.speed = 0.01f;
                Path_EvaluateSplinePoint(&data->spline, 0, 0.0f);
            } else {
                actor->main_state = OVL_LATE_STATE_DONE;
            }
        }
        if (data->spline.point_index == (s16)data->trigger_point_idx) {
            if (data->end_flag_idx != 0) {
                mission_flags[data->end_flag_idx] = 1;
                actor->main_state = OVL_LATE_STATE_DONE;
            }
        }

        Sfx_UpdateLooping3DSound(actor, &data->main_sfx);
        data->spline.progress += data->spline_step;
        Path_AdvanceEntityAlongSpline(actor, &data->spline);
        actor->phys_flags |= 1U;
        Ovl11_Mission_SteerGunship(actor);
        Ovl11_Mission_OrientGunshipTurret(actor);

        spin_accel = 0.0f;
        if (data->track_mode == OVL_GUNSHIP_TRACK_LOCKED) {
            fire_enabled = Ovl_GetVehicleMountFlagsByte(data);
            if (data->start_flag_idx == 0x10) {
                fire_enabled = 1;
            }
            if (fire_enabled != 0) {
                if (data->burst_active == 0) {
                    if (data->burst_cooldown-- <= 0) {
                        data->burst_active = 1;
                        data->burst_shots_left = (s32)burst_count_table[diff];
                    }
                } else if (data->burst_active == 1) {
                    spin_accel = 30.0f;
                    if (data->burst_cooldown-- <= 0) {
                        data->burst_cooldown = (s32)burst_cd_table[diff];
                        Ovl11_Mission_SetGunshipHoverTarget(actor, OVL_HOVER_TARGET_NOSE);
                        if (data->burst_shots_left-- <= 0) {
                            data->burst_active = 0;
                            data->burst_cooldown = 0x5A;
                        }
                    }
                }
            }

            if (data->chase_target_active != 0) {
                switch (data->rocket_phase) {
                case OVL_ROCKET_PHASE_WAIT_NEXT:
                    if (data->rocket_timer-- <= 0) {
                        data->rocket_phase = OVL_ROCKET_PHASE_FIRE_LEFT;
                    }
                    break;
                case OVL_ROCKET_PHASE_FIRE_LEFT:
                    Ovl11_Mission_SetGunshipHoverTarget(actor, OVL_HOVER_TARGET_LEFT_POD);
                    data->rocket_timer = 0x3C;
                    data->rocket_phase = OVL_ROCKET_PHASE_WAIT_RIGHT;
                    break;
                case OVL_ROCKET_PHASE_WAIT_RIGHT:
                    if (data->rocket_timer-- <= 0) {
                        data->rocket_phase = OVL_ROCKET_PHASE_FIRE_RIGHT;
                    }
                    break;
                case OVL_ROCKET_PHASE_FIRE_RIGHT:
                    Ovl11_Mission_SetGunshipHoverTarget(actor, OVL_HOVER_TARGET_RIGHT_POD);
                    data->rocket_phase = OVL_ROCKET_PHASE_WAIT_NEXT;
                    data->rocket_timer = (s32)rocket_cd_table[diff];
                    break;
                default:
                    break;
                }
            }
        }

        next_spin = data->barrel_spin + spin_accel;
        if (next_spin < 0.0f) {
            next_spin = 0.0f;
        } else if (next_spin > 800.0f) {
            next_spin = 800.0f;
        }
        data->barrel_spin = next_spin;

        if ((data->start_flag_idx == 0x10) && (gOvl11_TickStage_Buffer_2[0] != 0)) {
            if (data->damage_cooldown > 0) {
                data->damage_cooldown -= 1;
            } else if (actor->state_flags & 0x22U) {
                damage_scale = 1.0f;
                if (actor->state_flags & 2U) {
                    damage_scale = 0.05f;
                }
                if (data->hit_mask & 0x1000U) {
                    actor->health -= data->explosion_damage * damage_scale;
                    if (actor->state_flags & 0x20U) {
                        data->damage_cooldown = 0xF;
                    }
                    data->hit_mask = 0U;
                }
            }

            if ((actor->health <= ((f32)health_table[diff] * 0.5f)) && (TwineRandom_Range(5U) == 0U)) {
                Ovl11_Mission_FireGunshipCannon(actor);
            }
            actor->state_flags &= ~0x22U;
        }

        if (actor->health <= 0.0f) {
            actor->render_flags |= 0x100000U;
            Vfx_SpawnExplosion(actor, &actor->pos.x, 2.0f, 1);
            Surface_ApplyHitImpact(NULL, 250.0f, (actor->bounding_radius * 4.0f) + 6.0f, actor, &actor->pos, 0x20, NULL);
            actor->main_state = OVL_LATE_STATE_DONE;
            gOvl11_TickStage_Buffer_1[0] = 1;
            return;
        }
        break;

    case OVL_LATE_STATE_DONE:
        Sfx_StopLoopingChannel(&data->main_sfx);
        actor->state_flags |= 1U;
        break;

    default:
        break;
    }
}

void Ovl11_Mission_SteerGunship(void * gunship_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(gunship_actor);
    OvlGunshipData * data = Ovl_GunshipData(actor);
    OvlLateActor * candidates[16];
    OvlLateActor * cursor;
    OvlLateActor * chosen;
    OvlLateActor * player;
    Vec3f target_pos;
    f32 dx;
    f32 dz;
    f32 target_yaw;
    u32 count;
    s32 locked = 0;

    switch (data->track_mode) {
    case OVL_GUNSHIP_TRACK_SCAN:
        count = 0U;
        cursor = Ovl_ActorListHead();
        while (cursor != NULL) {
            if ((cursor->actor_type == OVL_LATE_TYPE_PLAYER) && (count < 16U)) {
                candidates[count++] = cursor;
            }
            cursor = cursor->next_global_actor;
        }
        if (count != 0U) {
            chosen = candidates[TwineRandom_Range(count)];
            data->aim_pos = chosen->pos;
            data->aim_actor = chosen;
            data->chase_target_active = 0;
            data->track_mode = OVL_GUNSHIP_TRACK_LOCKED;
            locked = 1;
        }
        break;

    case OVL_GUNSHIP_TRACK_LOCKED:
        chosen = data->aim_actor;
        if ((chosen->actor_type >= 3U) || (chosen->actor_type == 0U)) {
            data->track_mode = OVL_GUNSHIP_TRACK_SCAN;
        } else {
            target_pos = chosen->pos;
            dx = actor->pos.x - target_pos.x;
            dz = actor->pos.z - target_pos.z;
            target_yaw = (Math_Atan2Fast(dx, dz) * 651.8986f) - 1024.0f;
            if ((Vec2_LengthApprox(dx, dz) > 10.0f) && (Math_Fabsf((f32)((((s32)actor->rot.y - (s32)target_yaw) << 20) >> 20)) < 200.0f)) {
                data->aim_pos = target_pos;
                data->chase_target_active = data->track_mode;
                locked = 1;
            }
        }
        break;

    default:
        break;
    }

    if (locked == 0) {
        player = Ovl_PlayerActor();
        data->aim_actor = player;
        data->aim_pos = player->pos;
        data->chase_target_active = 0;
    }
}

void Ovl11_Mission_OrientGunshipTurret(void * gunship_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(gunship_actor);
    OvlGunshipData * data = Ovl_GunshipData(actor);
    Vec3f local_offset;
    Vec3f world_offset;
    s16 angles[3];
    OvlTransform3x3 mtx;

    angles[0] = (s16)(s32)actor->rot.x;
    angles[1] = (s16)(s32)actor->rot.y;
    angles[2] = (s16)(s32)actor->rot.z;
    Math_Matrix3x3FromEulerZYX(angles, &mtx);

    local_offset.x = -7.085002f;
    local_offset.y = -2.25f;
    local_offset.z = 0.0f;
    Math_Matrix3x3TransformVec3(&mtx, &local_offset, &world_offset);
    data->nose_gun_pos.x = world_offset.x + actor->pos.x;
    data->nose_gun_pos.y = world_offset.y + actor->pos.y;
    data->nose_gun_pos.z = world_offset.z + actor->pos.z;

    local_offset.x = -3.3f;
    local_offset.y = -2.5f;
    local_offset.z = -2.15252f;
    Math_Matrix3x3TransformVec3(&mtx, &local_offset, &world_offset);
    data->left_pod_pos.x = world_offset.x + actor->pos.x;
    data->left_pod_pos.y = world_offset.y + actor->pos.y;
    data->left_pod_pos.z = world_offset.z + actor->pos.z;

    local_offset.x = -3.3f;
    local_offset.y = -2.5f;
    local_offset.z = 2.16427f;
    Math_Matrix3x3TransformVec3(&mtx, &local_offset, &world_offset);
    data->right_pod_pos.x = world_offset.x + actor->pos.x;
    data->right_pod_pos.y = world_offset.y + actor->pos.y;
    data->right_pod_pos.z = world_offset.z + actor->pos.z;

    data->main_rotor->spin_x += 800.0f;
    data->tail_rotor->spin_y += 800.0f;
    data->rotor_anchor->rot.x += data->barrel_spin;
}

void Ovl11_Mission_SetGunshipHoverTarget(void * gunship_actor, s32 target_mode) {
    OvlLateActor * actor = Ovl_ActorFromVoid(gunship_actor);
    OvlGunshipData * data = Ovl_GunshipData(actor);
    Vec3f muzzle_pos;
    Vec3f target_pos;
    Vec3f fire_rot;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 jitter_scale;
    s32 weapon_id;

    if (target_mode == OVL_HOVER_TARGET_LEFT_POD) {
        muzzle_pos = data->left_pod_pos;
        weapon_id = 0x3A;
        jitter_scale = 2.0f;
    } else if (target_mode == OVL_HOVER_TARGET_RIGHT_POD) {
        muzzle_pos = data->right_pod_pos;
        weapon_id = 0x3A;
        jitter_scale = 2.0f;
    } else {
        muzzle_pos = data->nose_gun_pos;
        weapon_id = 0x39;
        jitter_scale = 0.5f;
    }

    target_pos = data->aim_pos;
    Vec3_AddRandomJitter(&target_pos, 2.0f * jitter_scale, jitter_scale);
    dx = target_pos.x - muzzle_pos.x;
    dy = target_pos.y - muzzle_pos.y;
    dz = target_pos.z - muzzle_pos.z;

    fire_rot.x = -(Math_Atan2Fast(dy, Vec2_LengthApprox(dx, dz)) * 651.8986f);
    fire_rot.y = Math_Atan2Fast(dx, dz) * 651.8986f;
    fire_rot.z = 0.0f;
    Projectile_SpawnAndFire(-1, actor, Ovl_ProjectileWeaponDef(weapon_id), &muzzle_pos, &fire_rot, 0, 0xDE000);
}

void Ovl11_Mission_SpawnImpactSparks(void * actor, f32 * hit_pos) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    Vec3f dir;
    Vec3f spark_vel;

    if (TwineRandom_Range(4U) == 0U) {
        dir.x = Random_Float(2.0f) - 1.0f;
        dir.y = Random_Float(2.0f) - 1.0f;
        dir.z = Random_Float(2.0f) - 1.0f;
        Vfx_SpawnDebrisBurst(self, hit_pos, &dir, 1.0f, TwineRandom_Range(4U) + 4U);
        Vfx_SpawnSparkBurst(self, hit_pos, 18.0f, 3U, 0x15, 0x1B);
        if (TwineRandom_Range(4U) == 0U) {
            spark_vel.x = 0.0f;
            spark_vel.y = 0.0f;
            spark_vel.z = 0.0f;
            Vec3_AddRandomJitter(&spark_vel, 0.1f, 0.05f);
            if (spark_vel.y < 0.0f) {
                spark_vel.y = -spark_vel.y;
            }
            Vfx_AdvanceAlongDirection(Vfx_SpawnBillboard(self->room, hit_pos, NULL, &spark_vel.x, 0.25f, 0.05f, 0x1B, 0xFB, 0x33, 0xFFU, 0x80808002U), &spark_vel.x);
        }
    }
}

void Ovl11_Mission_InitTurretProjectile(void * proj_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(proj_actor);
    OvlActorExtData * ext = Ovl_ActorExt(actor);

    switch (actor->actor_type) {
    case OVL_LATE_TYPE_GUARD:
        actor->state_flags |= 0x40000000U;
        ext->hit_damage = 500.0f;
        ext->ai_flags = (ext->ai_flags & 0xFFE1FFFFU) | 0x1C0000U;
        ext->hit_origin = actor->pos;
        ext->hit_impulse = 0.0f;
        break;
    case OVL_LATE_TYPE_PLAYER:
        actor->state_flags |= 0x40000000U;
        ext->boss_hit_damage = 500.0f;
        ext->boss_ai_flags = (ext->boss_ai_flags & 0xFFFF0FFFU) | 0xE000U;
        ext->boss_hit_origin = actor->pos;
        ext->boss_hit_impulse = 0.0f;
        break;
    default:
        break;
    }
}

void Ovl11_Mission_ApplyBlastDamage(void ** actor_list, f32 * center_pos, f32 radius, f32 damage) {
    OvlLateActor * cursor;
    OvlActorExtData * ext;
    Vec3f center = *Ovl_Vec3f(center_pos);

    if (actor_list != NULL) {
        cursor = Ovl_ActorFromVoid(*actor_list);
        while (cursor != NULL) {
            if (Vec3_DistanceApprox(center_pos, &cursor->pos) < radius) {
                if ((u32)(cursor->actor_type - 2U) < 2U) {
                    ext = Ovl_ActorExt(cursor);
                    cursor->state_flags |= 0x40000000U;
                    ext->boss_ai_flags = (ext->boss_ai_flags & 0xFFFF0FFFU) | 0x7000U;
                    ext->boss_hit_origin = center;
                    ext->boss_hit_damage = damage;
                    ext->boss_hit_impulse = 0.0f;
                }
                if ((cursor->actor_type == OVL_LATE_TYPE_GUARD) && (cursor->main_state != 0x27)) {
                    ext = Ovl_ActorExt(cursor);
                    cursor->state_flags |= 0x40000000U;
                    ext->ai_flags = (ext->ai_flags & 0xFFE1FFFFU) | 0xE0000U;
                    ext->hit_origin = center;
                    ext->hit_damage = damage;
                    ext->hit_impulse = 0.0f;
                }
            }
            cursor = cursor->next_room_actor;
        }
    }
}

s32 Ovl11_Mission_CheckGunshipLineOfSight(void * gunship_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(gunship_actor);
    OvlSalvoData * data = Ovl_SalvoData(actor);
    OvlTransform3x3 mtx;
    s16 angles[3];
    Vec3f beam_pts[3];
    Vec3f hit_pos;
    s32 hit_material;
    Vec3f * offsets = Ovl_GunshipBeamOffsets();
    s32 i;

    angles[0] = (s16)(s32)actor->rot.x;
    angles[1] = (s16)(s32)actor->rot.y;
    angles[2] = (s16)(s32)actor->rot.z;
    Math_Matrix3x3FromEulerZYX(angles, &mtx);

    for (i = 0; i < 3; i++) {
        Math_Matrix3x3TransformVec3(&mtx, &offsets[i], &beam_pts[i]);
        Vec3_Add(&actor->pos, &beam_pts[i], &beam_pts[i]);
    }

    Ovl_ApplyBlastInRoom(actor->room, &beam_pts[0].x, 1.0f, 100.0f);
    Ovl_ApplyBlastInRoom(actor->room, &beam_pts[1].x, 1.0f, 100.0f);
    Ovl_ApplyBlastInRoom(actor->room, &beam_pts[2].x, 1.0f, 100.0f);

    if ((Light_CollectAffectingLights(&beam_pts[0], &beam_pts[1], actor->room, &hit_pos, &hit_material, 0, 0x7E600, 1, 0) & 0xFF) != 0) {
        if ((Light_CollectAffectingLights(&beam_pts[1], &beam_pts[2], actor->room, &hit_pos, &hit_material, 0, 0x7E600, 1, 0) & 0xFF) == 0) {
            Sfx_UpdateLooping3DSound(actor, &data->sfx_b);
        } else {
            Sfx_StopLoopingChannel(&data->sfx_b);
            return 0;
        }
    }

    Ovl11_Mission_SpawnImpactSparks(actor, &hit_pos.x);
    if (hit_material == 2) {
        Ovl11_Mission_InitTurretProjectile(Ovl_LevelTargetActor());
        return 1;
    }
    return 1;
}

void * Ovl11_Mission_SpawnMissileSalvo(void * pos, void * rot, s16 target_idx) {
    OvlSpawnPointDesc * desc = Ovl_SpawnDesc(pos);
    OvlLateActor * actor = Ovl_AllocActor(0x5C, NULL, NULL);
    OvlSalvoData * data;
    OvlPathNode * first_node;
    OvlParticleSlot * rotor_a;
    OvlParticleSlot * rotor_b;

    if (actor != NULL) {
        data = Ovl_SalvoData(actor);
        data->start_flag_idx = (u8)desc->param_2c;
        data->wp_a_idx = (u8)desc->param_2e;
        data->wp_a_flag = (u8)desc->param_30;
        data->wp_b_idx = (u8)desc->param_32;
        data->wp_b_flag = (u8)desc->param_34;
        data->wp_c_idx = (u8)desc->param_36;
        data->spline.points = Ovl_PathNodes(rot);
        data->spline.point_count = target_idx;
        data->spline.point_index = 0;
        data->spline.progress = 0.0f;
        data->spline.speed = 0.01f;
        data->wp_c_flag = (u8)desc->param_38;
        if (desc->duration == 0) {
            desc->duration = 0xF0U;
        }
        data->spline_step = 1.0f / (f32)desc->duration;
        Path_EvaluateSplinePoint(&data->spline, 0, 0.0f);

        actor->actor_type = OVL_LATE_TYPE_SPLINE_VEHICLE;
        actor->main_state = OVL_LATE_STATE_IDLE;
        actor->sub_state = 0;
        first_node = data->spline.points;
        actor->prev_pos = first_node->pos;
        actor->pos = actor->prev_pos;
        actor->prev_rot = first_node->rot;
        actor->rot = actor->prev_rot;

        ModelAsset_AttachToActor(actor, (s32)desc->asset_entry, (s32)*desc->bank_ptr);
        actor->render_flags |= 0x600U;
        actor->phys_flags |= 0x20000U;

        rotor_a = Ovl_AllocParticleSlot();
        data->rotor_a = rotor_a;
        ModelAsset_SetVisualEntry(rotor_a, 0, 0x167);
        rotor_a->offset.x = 0.0f;
        rotor_a->offset.y = 0.0f;
        rotor_a->offset.z = 0.0f;
        rotor_a->visual_flags = 0U;
        ListNode_InsertBeforeOffset8(rotor_a, actor);

        rotor_b = Ovl_AllocParticleSlot();
        data->rotor_b = rotor_b;
        ModelAsset_SetVisualEntry(rotor_b, 2, 0x167);
        rotor_b->offset.x = 8.1f;
        rotor_b->offset.y = 1.67f;
        rotor_b->offset.z = -0.35f;
        rotor_b->visual_flags = 0U;
        ListNode_InsertBeforeOffset8(rotor_b, actor);

        data->sfx_a.sound_id = 0x22CU;
        data->sfx_a.loop_param_a = 0U;
        data->sfx_a.loop_param_b = 0U;
        data->sfx_a.loop_param_c = 0U;
        data->sfx_a.alpha = 0xFFU;
        data->sfx_a.active = 1U;
        data->sfx_a.volume = (f32)gOvl11_SpawnMissileSalvo_State_2;
        data->sfx_a.voice_handle = -1;
        data->sfx_a.ref_dist = 1000.0f;
        data->sfx_a.max_dist = 1000.0f;
        data->sfx_a.pitch = (f32)gOvl11_SpawnMissileSalvo_State_4;

        data->sfx_b.sound_id = 0x1B6U;
        data->sfx_b.loop_param_c = 0U;
        data->sfx_b.loop_param_a = 0U;
        data->sfx_b.loop_param_b = 0U;
        data->sfx_b.alpha = 0x46U;
        data->sfx_b.active = 1U;
        data->sfx_b.volume = (f32)gOvl11_SpawnMissileSalvo_State_1;
        data->sfx_b.voice_handle = -1;
        data->sfx_b.ref_dist = 1000.0f;
        data->sfx_b.max_dist = 1000.0f;
        data->sfx_b.pitch = (f32)gOvl11_SpawnMissileSalvo_State_3;
    }
    return actor;
}

void Ovl11_Mission_TickGunshipRotors(void * gunship_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(gunship_actor);
    OvlSalvoData * data = Ovl_SalvoData(actor);
    u8 * mission_flags = Ovl_MissionFlags();
    s32 can_start;

    data->rotor_a->spin_x += 800.0f;
    data->rotor_b->spin_y += 800.0f;

    switch (actor->main_state) {
    case OVL_LATE_STATE_IDLE:
        if (data->start_flag_idx == 0) {
            can_start = 1;
        } else {
            can_start = (mission_flags[data->start_flag_idx] == 1);
        }
        if (can_start != 0) {
            actor->main_state = OVL_LATE_STATE_ACTIVE;
            Ovl_AssignActorToDefaultRoom(actor);
        }
        return;

    case OVL_LATE_STATE_ACTIVE:
        Sfx_UpdateLooping3DSound(actor, &data->sfx_a);
        data->spline.progress += data->spline_step;
        Path_AdvanceEntityAlongSpline(actor, &data->spline);

        if ((data->spline.point_index == (s16)data->wp_a_idx) && (data->wp_a_flag != 0)) {
            mission_flags[data->wp_a_flag] = 1;
        }
        if ((data->spline.point_index == (s16)data->wp_b_idx) && (data->wp_b_flag != 0)) {
            mission_flags[data->wp_b_flag] = 1;
        }
        if ((data->spline.point_index == (s16)data->wp_c_idx) && (data->wp_c_flag != 0)) {
            mission_flags[data->wp_c_flag] = 1;
        }
        if (data->spline.point_index == (data->spline.point_count - 4)) {
            actor->main_state = OVL_LATE_STATE_EXIT;
        }

        actor->phys_flags |= 1U;
        Ovl11_Mission_CheckGunshipLineOfSight(actor);
        if (actor->state_flags & 0x20U) {
            actor->render_flags |= 0x100000U;
            Vfx_SpawnExplosion(actor, &actor->pos.x, 2.0f, 1);
            Surface_ApplyHitImpact(NULL, 250.0f, (actor->bounding_radius * 4.0f) + 4.0f, actor, &actor->pos, 0x20, NULL);
            actor->main_state = OVL_LATE_STATE_EXIT;
            return;
        }
        break;

    case OVL_LATE_STATE_EXIT:
        Sfx_StopLoopingChannel(&data->sfx_a);
        Sfx_StopLoopingChannel(&data->sfx_b);
        actor->state_flags |= 1U;
        break;

    default:
        break;
    }
}
