/* Modular unit level/projectile_physics_ops. */

#include "game_api.h"
#include "level/portal_and_collision.h"


void Projectile_StepFlight(WorldActor * proj_actor, ProjectileState * proj) {
    WorldRoom * start_room = proj_actor->room;
    f32 best_hit_dist = 32768.0f;
    s32 hit_kind = 0;
    WorldActor * hit_target = NULL;
    PortalStaticProp * hit_prop_1 = NULL;
    WorldActor * hit_actor_1 = NULL;
    PortalStaticProp * hit_prop_2 = NULL;
    WorldActor * hit_actor_2 = NULL;
    WorldRoom * portal_room = NULL;
    RoomNeighborNode * portal_decal = NULL;
    Vec3f next_pos;
    Vec3f hit_pos;
    Vec3f sweep_hit_pos;
    Vec3f actor_hit_pos;
    Vec3f hit_normal;
    f32 step_dist;
    s32 surface_mat = 0;
    s32 decal_id = -1;

    next_pos = proj_actor->pos;
    switch ((ProjectileSubState)proj_actor->sub_state) {
        case PROJ_STATE_FLIGHT: {
            ProjectileDef * def = proj->def;
            u32 flags60 = def->flags_60;
            s32 apply_grav = 0;

            step_dist = proj->speed;
            if ((flags60 & 0x10U) != 0U) {
                proj->timer -= 0.08166667f;
                apply_grav = 1;
            } else if (def->lifetime < proj->timer) {
                if ((flags60 & 0x200U) != 0U) {
                    proj_actor->sub_state = PROJ_STATE_EXPIRED;
                } else {
                    proj->timer -= 0.16333334f;
                    apply_grav = 1;
                }
            }

            if (apply_grav != 0) {
                proj->dir.y += proj->timer * 0.033333335f;
                Vec3_ToPitchYawApprox(&proj_actor->rot, proj->dir.x, proj->dir.y, proj->dir.z);
                proj_actor->rot.x = -proj_actor->rot.x;
            }
            break;
        }
        case PROJ_STATE_EXPIRED:
            Camera_DestroyPlayerCameraActor(proj->tracer_camera_actor);
            proj_actor->state_flags |= 0x1U;
            if (proj->def->sfx_id != 0U) {
                Sfx_StopLoopingChannel(&proj->sfx_handle);
            }
            return;
        case PROJ_STATE_STICK:
            proj->timer = 0.0f;
            step_dist = proj->timer;
            break;
        default:
            step_dist = (Random_Float(0.5f) + 0.5f) * proj->speed;
            proj_actor->sub_state += 1;
            break;
    }

    next_pos.x += step_dist * proj->dir.x;
    next_pos.y += step_dist * proj->dir.y;
    next_pos.z += step_dist * proj->dir.z;
    proj->distance_traveled += step_dist;
    gCamera_RenderSceneForViewport_Counter += 1;

    if (((proj->def->flags_60 & 0x1000U) != 0U) && (proj->speed < proj->def->speed)) {
        proj->speed += (f32)(proj->def->speed * 0.02);
    }
    if ((proj->def->flags_60 & 0x2U) != 0U) {
        Projectile_SpawnSmokeTrail(proj_actor);
    }
    if ((proj->def->flags_60 & 0x40U) != 0U) {
        Projectile_SpawnFlameTrail(proj_actor);
    }

    if ((next_pos.y < start_room->mesh_hdr->water_height) && ((proj->def->flags_60 & 0x8000U) == 0U)) {
        Vfx_SpawnSmokePuff(proj_actor->room, 2U, &proj_actor->prev_pos.x, &next_pos.x);
    }

    {
        void * portal_decal_out = NULL;
        void * portal_hit_ptr;

        Level_SetCollisionHitProp(NULL);
        Level_SetCollisionHitActor(NULL);
        portal_hit_ptr = Surface_ResolveBulletImpact(
            0,
            0,
            start_room,
            &proj_actor->pos.x,
            &next_pos.x,
            &sweep_hit_pos.x,
            &portal_decal_out);
        portal_room = portal_hit_ptr;
        portal_decal = portal_decal_out;

        if (portal_room != NULL) {
            best_hit_dist = Vec3_Distance(&proj->prev_pos, &sweep_hit_pos);
            if (((proj->def->flags_60 & 0x8000U) != 0U) && ((portal_decal->flags_26 & 0x1000U) != 0U)) {
                next_pos = sweep_hit_pos;
                hit_pos = sweep_hit_pos;
                hit_prop_1 = NULL;
                hit_actor_1 = NULL;
                hit_kind = 1;
                Level_SetCollisionHitProp(NULL);
                Level_SetCollisionHitActor(NULL);
            }
        }
    }

    if ((Collision_SweepRoomGeometry(
            Collision_IntersectSegmentTriangle,
            start_room,
            &proj_actor->pos.x,
            &proj->dir.x,
            &hit_pos.x,
            step_dist,
            &hit_normal,
            (proj->def->impact_cb != NULL) ? 1 : 0,
            0) & 0xFF) != 0) {
        f32 dist = Vec3_Distance(&proj->prev_pos, &hit_pos);
        if (dist < best_hit_dist) {
            hit_kind = 1;
            best_hit_dist = dist;
            hit_prop_1 = Level_GetCollisionHitProp();
            hit_actor_1 = Level_GetCollisionHitActor();
            next_pos = hit_pos;
            portal_room = NULL;
        }
    }

    {
        void * room_arg = start_room;
        WorldActor * seg_actor = Collision_TestSegmentActorMesh(
            room_arg,
            &proj_actor->pos.x,
            &next_pos.x,
            (s32)proj->flags_24,
            &actor_hit_pos,
            1U,
            ((proj->def->flags_60 & 0x2000U) != 0U) ? 1U : 0U,
            0);
        if (seg_actor != NULL) {
            f32 dist = Vec3_Distance(&proj->prev_pos, &actor_hit_pos);
            if ((dist < best_hit_dist) || (hit_kind == 0)) {
                hit_kind = 2;
                best_hit_dist = dist;
                hit_target = seg_actor;
                hit_prop_2 = Level_GetCollisionHitProp();
                hit_actor_2 = Level_GetCollisionHitActor();
                next_pos = actor_hit_pos;
                portal_room = NULL;
            }
        }
    }

    if ((proj->def->flags_60 & 0x20U) != 0U) {
        if ((proj->flags_24 & 0x80000U) != 0U) {
            TwineVisualComponent_SetRenderFlags(proj_actor);
            ModelAsset_AttachToActor(proj_actor, 5, 0x1B);
            proj_actor->visual_r_7F = 0xFFU;
            proj_actor->visual_g_80 = 0xA0U;
            proj_actor->visual_b_81 = 0x0AU;
            proj_actor->flags_58 |= 0x18000U;
            proj_actor->height = (hit_kind != 0) ? best_hit_dist : step_dist;
        }
    } else {
        ModelAsset_AttachToActor(proj_actor, proj->def->model_id, proj->def->model_bank);
        proj_actor->height = 0.0625f;
        if (proj->def->model_id != -1) {
            TwineVisualComponent_SetRenderFlags(proj_actor);
        }
    }

    if (portal_room != NULL) {
        Level_SetCollisionHitProp(NULL);
        Level_SetCollisionHitActor(NULL);
    } else if (hit_kind == 1) {
        Level_SetCollisionHitProp(hit_prop_1);
        Level_SetCollisionHitActor(hit_actor_1);
    } else if (hit_kind == 2) {
        Level_SetCollisionHitProp(hit_prop_2);
        Level_SetCollisionHitActor(hit_actor_2);
        hit_normal.x = 0.0f;
        hit_normal.y = 0.0f;
        hit_normal.z = 0.0f;
    }

    Level_SetLastProjectileHitOwner(hit_target);
    if (proj->def->impact_cb != NULL) {
        if (hit_kind != 0) {
            proj->def->impact_cb(proj_actor, &hit_normal, &next_pos);
            proj_actor->state_flags |= 0x1U;
            return;
        }
    }

    if (hit_kind == 1) {
        if (Level_GetCollisionHitActor() != NULL) {
            u32 def_flags64 = proj->def->flags_64;
            Level_GetCollisionHitActor()->state_flags |= proj->flags_28;
            if ((def_flags64 & 0x200U) != 0U) {
                Level_GetCollisionHitActor()->state_flags |= 0x40U;
            } else if ((def_flags64 & 0x400U) != 0U) {
                Level_GetCollisionHitActor()->state_flags |= 0x80U;
            } else if ((def_flags64 & 0x800U) != 0U) {
                Level_GetCollisionHitActor()->state_flags |= 0x100U;
            } else if ((def_flags64 & 0x2U) != 0U) {
                Level_GetCollisionHitActor()->state_flags |= 0x20U;
            } else if ((def_flags64 & 0x1U) != 0U) {
                Level_GetCollisionHitActor()->state_flags |= 0x2U;
            }
        }

        if ((proj->def->flags_64 & 0x20U) != 0U) {
            {
                void * sfx_pos = &hit_pos;
                Sfx_PlayAtPosById(0x116, sfx_pos);
            }
            if ((Level_GetCollisionHitProp() != NULL) && ((Level_GetCollisionHitProp()->flags & 0x1000000U) != 0U)) {
                WorldActor * slot_actor = Level_GetPlayerActorSlots()[proj->player_slot];
                ActorPoseState * slot_pose = slot_actor->extra_state;
                Vec3f ray_pos = hit_pos;
                ray_pos.y -= 0.1f;

                if ((Collision_RaycastWorldAndActors(
                        start_room,
                        &ray_pos.x,
                        &slot_pose->eye_pos_F8,
                        NULL,
                        100.0f,
                        NULL,
                        NULL,
                        0) & 0xFF) != 0) {
                    {
                        void * sfx_pos = &ray_pos;
                        Sfx_PlayAtPosById(0x117, sfx_pos);
                    }
                    slot_pose->hit_pos_EC = ray_pos;
                    slot_pose->hit_flag_19C = 1U;
                    gPlayer_Respawn_State_2 = 0;
                    proj_actor->state_flags |= 0x1U;
                    return;
                }
            } else {
                proj_actor->state_flags |= 0x1U;
                return;
            }
        }
    }

    if (hit_kind != 0) {
        if ((proj->def->flags_64 & 0x1U) != 0U) {
            Vec3f rand_vec;
            rand_vec.x = (f32)TwineRandom_Range(0x1000U);
            rand_vec.y = (f32)TwineRandom_Range(0x1000U);
            rand_vec.z = (f32)TwineRandom_Range(0x1000U);

            if (hit_kind == 1) {
                {
                    void * room_arg = start_room;
                    Actor_NotifyRadius(room_arg, 2, 0x20000, &hit_pos, 0.0f, hit_kind);
                }
                if ((Level_GetCollisionHitActor() != NULL) && (Level_GetCollisionHitActor()->actor_type == 0x67) && (proj->owner_actor_type == 2)) {
                    ActorPoseState * pose = Level_GetCollisionHitActor()->extra_state;
                    pose->impact_rot_9C = proj->prev_pos;
                    pose->impact_radius_AC = proj->def->blast_radius;
                    pose->impact_sub_id_B0 = (s32)(proj->def->type & 0xFFU);
                    pose->impact_flags_B4 = (s32)proj->flags_24;
                }
                if ((Level_GetCollisionHitActor() != NULL) && ((Level_GetCollisionHitActor()->flags_5C & 0x2U) != 0U)) {
                    if (TwineRandom_Range(4U) == 0U) {
                        Level_GetCollisionHitActor()->state_flags |= 0x1U;
                        if (Level_GetCollisionHitActor()->prop_def != NULL) {
                            Decal_ComputeSurfaceNormal((s32)(u64)&Level_GetCollisionHitActor()->pos, &hit_pos, 5.0f);
                            Decal_PlaceOrientedMark(
                                Level_GetCollisionHitActor()->prop_def,
                                start_room,
                                (s32)(u64)&Level_GetCollisionHitActor()->pos,
                                Level_GetCollisionHitActor()->rot.y,
                                Level_GetCollisionHitActor()->rot.z,
                                Level_GetCollisionHitActor()->rot.x,
                                1,
                                1);
                            {
                                void * sfx_pos = &hit_pos;
                                Sfx_PlayBulletImpact(sfx_pos);
                            }
                            proj_actor->sub_state = 2;
                            return;
                        }
                    }
                }

                if ((Level_GetCollisionHitProp() != NULL) && ((Level_GetCollisionHitProp()->flags & 0x2U) != 0U)) {
                    if (Level_GetCollisionHitProp()->prop_def != NULL) {
                        RoomPropCursor cursor;
                        cursor.room = Level_GetCollisionHitProp()->room;
                        while (cursor.prop != NULL) {
                            if (cursor.prop->next == Level_GetCollisionHitProp()) {
                                cursor.prop->next = Level_GetCollisionHitProp()->next;
                                break;
                            }
                            cursor.prop = cursor.prop->next;
                        }
                        Decal_ComputeSurfaceNormal((s32)(u64)&Level_GetCollisionHitProp()->origin, &hit_pos, 5.0f);
                        Decal_PlaceOrientedMark(
                            Level_GetCollisionHitProp()->prop_def,
                            start_room,
                            (s32)(u64)&Level_GetCollisionHitProp()->origin,
                            Level_GetCollisionHitProp()->rot_rad.x * 651.8986206f,
                            Level_GetCollisionHitProp()->rot_rad.y * 651.8986206f,
                            Level_GetCollisionHitProp()->rot_rad.z * 651.8986206f,
                            1,
                            1);
                        {
                            void * sfx_pos = &hit_pos;
                            Sfx_PlayBulletImpact(sfx_pos);
                        }
                        Level_GetCollisionHitProp()->flags = 0U;
                        proj_actor->sub_state = 2;
                        return;
                    }
                }

                if (gStageMenu_BootConfig == 0) {
                    Vfx_SpawnBillboard(
                        proj_actor->room,
                        &hit_pos.x,
                        &proj_actor->rot,
                        NULL,
                        0.1f,
                        1.025f,
                        0x19,
                        0xFBU,
                        0x17U,
                        0x80U,
                        0x8080800CU);

                    if (Level_GetCollisionHitProp() != NULL) {
                        Vec3f neg_n;
                        Vec3f local_n;
                        Vec3f billboard_rot;
                        f32 horiz;

                        neg_n.x = -hit_normal.x;
                        neg_n.y = -hit_normal.y;
                        neg_n.z = -hit_normal.z;
                        if (((Level_GetCollisionHitProp()->flags_5C >> 23) & 0x2U) != 0U) {
                            Matrix3x3 inv_mtx;
                            Matrix_BuildRotationAndInverse(Level_GetCollisionHitProp(), (s32)(u64)&inv_mtx, 0);
                            Math_Matrix3x3RotateVec3(&inv_mtx, &neg_n, &local_n);
                        } else {
                            local_n = neg_n;
                        }

                        horiz = Math_SqrtfSafe((local_n.x * local_n.x) + (local_n.z * local_n.z));
                        billboard_rot.x = -(Math_Atan2Fast(local_n.y, horiz) * 651.8986206f);
                        billboard_rot.y = Math_Atan2Fast(local_n.x, local_n.z) * 651.8986206f;
                        billboard_rot.z = 0.0f;
                        Vfx_SpawnBillboard(
                            proj_actor->room,
                            &hit_pos.x,
                            &billboard_rot,
                            NULL,
                            3.0f,
                            1.25f,
                            7,
                            0x1BU,
                            0x22U,
                            0xFFA00AC0U,
                            0x8080803CU);
                    }
                }

                rand_vec.x = (f32)TwineRandom_Range(0x1000U);
                rand_vec.y = (f32)TwineRandom_Range(0x1000U);
                rand_vec.z = (f32)TwineRandom_Range(0x1000U);
                Vfx_SpawnBillboard(
                    proj_actor->room,
                    &hit_pos.x,
                    &proj_actor->rot,
                    NULL,
                    Random_Float(1.5f) + 1.5f,
                    1.5f,
                    8,
                    0x1BU,
                    0x17U,
                    0xFFFF00FFU,
                    0x8080807FU);
                (void)rand_vec;
            }
        }

        if ((proj->def->flags_64 & 0x2U) != 0U) {
            if ((proj->def->flags_64 & 0x1000U) != 0U) {
                Vec3f * exp_pos = (hit_kind == 1) ? &hit_pos : &actor_hit_pos;
                Surface_ApplyHitImpact(
                    proj->def,
                    proj->def->damage,
                    proj->def->blast_radius,
                    proj_actor,
                    exp_pos,
                    (s32)proj->flags_24,
                    NULL);
                Vfx_SpawnBillboard(
                    proj_actor->room,
                    &exp_pos->x,
                    &proj_actor->rot,
                    NULL,
                    0.75f,
                    1.09f,
                    0x1D,
                    0xFBU,
                    0x22U,
                    0xFFFF00FFU,
                    0x80808010U);
                Camera_ApplyExplosionShake(exp_pos, 0.002f);
                {
                    void * sfx_pos = exp_pos;
                    Sfx_PlayExplosion(sfx_pos);
                }
                proj_actor->sub_state = 2;
                return;
            } else if (hit_kind == 1) {
                if ((Level_GetCollisionHitActor() != NULL) && (Level_GetCollisionHitActor()->actor_type == 0x67) && (proj->owner_actor_type == 2)) {
                    ActorPoseState * pose = Level_GetCollisionHitActor()->extra_state;
                    pose->impact_rot_9C = proj->prev_pos;
                    pose->impact_radius_AC = proj->def->blast_radius;
                    pose->impact_sub_id_B0 = (s32)(proj->def->type & 0xFFU);
                    pose->impact_flags_B4 = (s32)proj->flags_24;
                }
                Vfx_SpawnExplosion(proj_actor, &hit_pos.x, (f32)(proj->def->blast_radius * 0.1), 1U);
                Surface_ApplyHitImpact(
                    proj->def,
                    proj->def->damage,
                    proj->def->blast_radius,
                    proj_actor,
                    &hit_pos,
                    (s32)proj->flags_24,
                    NULL);
                Projectile_ApplyHitToTarget(proj_actor, proj, &hit_pos);
                proj_actor->sub_state = 2;
                return;
            } else {
                Vfx_SpawnExplosion(proj_actor, &actor_hit_pos.x, (f32)(proj->def->blast_radius * 0.1), 1U);
                Surface_ApplyHitImpact(
                    proj->def,
                    proj->def->damage,
                    proj->def->blast_radius,
                    proj_actor,
                    &actor_hit_pos,
                    (s32)proj->flags_24,
                    NULL);
                proj_actor->sub_state = 2;
                return;
            }
        }

        if ((proj->def->flags_64 & 0x4U) != 0U) {
            if (hit_kind == 1) {
                Camera_SpawnPlayerCameraActor(&hit_pos, &hit_normal, 0x1D);
            }
            proj_actor->sub_state = 2;
            return;
        }

        if ((proj->def->flags_64 & 0xE00U) != 0U) {
            if (hit_kind == 1) {
                proj_actor->sub_state = 2;
                return;
            }
        }
    }

    if ((proj->def->flags_64 & 0x100U) != 0U) {
        proj->life_ticks -= 1;
        if (((proj->def->flags_64 & 0x1000U) != 0U) && ((hit_kind == 2) || (proj->life_ticks < 0))) {
            Vfx_SpawnBillboard(
                proj_actor->room,
                &proj_actor->pos.x,
                &proj_actor->rot,
                NULL,
                0.75f,
                1.09f,
                0x1D,
                0xFBU,
                0x22U,
                0xFFFF00FFU,
                0x80808010U);
            Surface_ApplyHitImpact(
                proj->def,
                proj->def->damage,
                proj->def->blast_radius,
                proj_actor,
                &proj_actor->pos,
                (s32)proj->flags_24,
                NULL);
            Camera_ApplyExplosionShake(&proj_actor->pos, 0.002f);
            {
                void * sfx_pos = &proj_actor->pos;
                Sfx_PlayExplosion(sfx_pos);
            }
            proj_actor->sub_state = 2;
            return;
        }

        if (((proj->def->flags_64 & 0x4000U) != 0U) && ((proj->life_ticks % 100 == 0) || (proj->life_ticks % 30 == 0))) {
            Vfx_SpawnBillboard(
                proj_actor->room,
                &proj_actor->pos.x,
                &proj_actor->rot,
                NULL,
                2.25f,
                0.9f,
                0x18,
                0xFBU,
                0x22U,
                0xFF000080U,
                PROJ_SPARK_COLOR_OUTER);
            {
                void * sfx_pos = &proj_actor->pos;
                Sfx_PlayAtPosById(0xE9, sfx_pos);
            }
        }

        if ((hit_kind == 2) || (proj->life_ticks < 0)) {
            Vfx_SpawnExplosion(proj_actor, &proj_actor->pos.x, (f32)(proj->def->blast_radius * 0.1), 1U);
            Surface_ApplyHitImpact(
                proj->def,
                proj->def->damage,
                proj->def->blast_radius,
                proj_actor,
                &proj_actor->pos,
                (s32)proj->flags_24,
                NULL);
            proj_actor->sub_state = 2;
            return;
        }
    }

    if (((proj->def->flags_64 & 0x80U) != 0U) && (hit_kind == 1)) {
        if (Level_GetCollisionHitActor() != NULL) {
            Vfx_SpawnExplosion(proj_actor, &hit_pos.x, (f32)(proj->def->blast_radius * 0.1), 1U);
            Surface_ApplyHitImpact(
                proj->def,
                proj->def->damage,
                proj->def->blast_radius,
                proj_actor,
                &hit_pos,
                (s32)proj->flags_24,
                NULL);
            proj_actor->sub_state = 2;
            return;
        } else {
            void * sfx_pos = &hit_pos;
            Sfx_PlayAtPosById(0x116, sfx_pos);
            proj_actor->sub_state = 3;
        }
    }

    if (((proj->def->flags_64 & 0x40U) != 0U) && (hit_kind == 1)) {
        Vec3f norm_dir;
        Vec3f rot_norm;
        Vec3f rand_norm;
        Vec3f world_norm;
        f32 dot2;
        f32 bounce_scale;
        f32 speed_len;

        proj->prev_pos = proj->dir;
        rot_norm = hit_normal;
        if ((Level_GetCollisionHitProp() != NULL) && (((Level_GetCollisionHitProp()->flags_5C >> 23) & 0x2U) != 0U)) {
            Matrix3x3 mtx;
            Matrix_BuildRotationAndInverse(Level_GetCollisionHitProp(), (s32)(u64)&mtx, 0);
            Math_Matrix3x3RotateVec3InPlace(&mtx, &rot_norm);
        }

        dot2 = 2.0f * ((rot_norm.x * proj->prev_pos.x) + (rot_norm.y * proj->prev_pos.y) + (rot_norm.z * proj->prev_pos.z));
        proj->dir.x = proj->prev_pos.x - (dot2 * rot_norm.x);
        proj->dir.y = proj->prev_pos.y - (dot2 * rot_norm.y);
        proj->dir.z = proj->prev_pos.z - (dot2 * rot_norm.z);

        next_pos.x = hit_pos.x + (hit_normal.x * 0.01f);
        next_pos.y = hit_pos.y + (hit_normal.y * 0.01f);
        next_pos.z = hit_pos.z + (hit_normal.z * 0.01f);
        proj->prev_pos = hit_pos;
        Vec3_ToPitchYawApprox(&proj_actor->rot, proj->dir.x, proj->dir.y, proj->dir.z);
        proj_actor->rot.x = -proj_actor->rot.x;

        Vec3_Normalize(&norm_dir, &proj->dir);
        Vec3_Normalize(&world_norm, &proj->dir);
        bounce_scale = ((norm_dir.x * world_norm.x) + (norm_dir.y * world_norm.y) + (norm_dir.z * world_norm.z)) + 1.0f;
        if ((proj->def->flags_64 & 0x2000U) != 0U) {
            bounce_scale *= 0.5f;
        } else {
            bounce_scale = 0.0f;
        }
        proj->dir.x *= bounce_scale;
        proj->dir.y *= bounce_scale;
        proj->dir.z *= bounce_scale;
        (void)rand_norm;

        speed_len = Math_SqrtfSafe((proj->dir.x * proj->dir.x) + (proj->dir.y * proj->dir.y) + (proj->dir.z * proj->dir.z));
        if ((speed_len < 0.1f) && (proj->timer < hit_normal.y)) {
            if (proj->splash_count < 2U) {
                void * sfx_pos = &proj_actor->pos;
                Sfx_PlayWaterSplash(sfx_pos, proj->splash_count);
            }
            proj->splash_count += 1U;
        }
    }

    if ((proj->def->flags_64 & 0x3U) != 0U) {
        if (hit_kind == 1) {
            if (Level_GetCollisionHitProp() != NULL) {
                surface_mat = (s32)Level_GetCollisionHitProp()->prop_def->surface_material;
            }
            if (Level_GetCollisionHitActor() != NULL) {
                surface_mat = (s32)Level_GetCollisionHitActor()->prop_def->surface_material;
            }

            {
                void * sfx_pos = &hit_pos;
                Sfx_PlaySurfaceImpactByMaterial(sfx_pos, surface_mat);
            }

            switch ((SurfaceMaterialDecalIndex)(surface_mat - 1)) {
                case SURFACE_MAT_IDX_CONCRETE:
                case SURFACE_MAT_IDX_METAL:
                    decal_id = 1;
                    break;
                case SURFACE_MAT_IDX_GLASS:
                    decal_id = 0xB;
                    break;
                case SURFACE_MAT_IDX_WATER_OR_TILE:
                    decal_id = 0x1D;
                    break;
                case SURFACE_MAT_IDX_DIRT: {
                    void * sfx_pos = &hit_pos;
                    Sfx_PlayGuardGunshot(sfx_pos);
                    Vfx_SpawnBillboard(
                        proj_actor->room,
                        &hit_pos.x,
                        NULL,
                        NULL,
                        0.25f,
                        1.05f,
                        0x1C,
                        0x1BU,
                        0x2CU,
                        0x40008080U,
                        0x80808008U);
                    break;
                }
                case SURFACE_MAT_IDX_WOOD:
                case SURFACE_MAT_IDX_SNOW:
                case SURFACE_MAT_IDX_CARPET:
                case SURFACE_MAT_IDX_PLASTER:
                default:
                    break;
            }

            if (Projectile_ApplyHitToTarget(proj_actor, proj, &hit_pos) != 0) {
                decal_id = -1;
            }

            if (Level_GetCollisionHitProp() != NULL) {
                if ((Level_GetCollisionHitProp()->flags & 0x80U) != 0U) {
                    WorldRoom * fade_room = proj_actor->room;
                    if ((fade_room != NULL) && (PropEffect_SpawnFadeController(fade_room) != NULL)) {
                        Vec3f down_dir = { 0.0f, -1.0f, 0.0f };
                        Vec3f shard_pos;
                        Matrix3x3 shard_mtx;
                        s32 shard_idx;

                        {
                            void * sfx_pos = &Level_GetCollisionHitProp()->pos;
                            Sfx_PlayBulletImpact(sfx_pos);
                        }
                        Level_GetCollisionHitProp()->flags_5C &= ~0x1C1U;
                        Level_GetCollisionHitProp()->flags &= ~0x80U;
                        Matrix_BuildRotationAndInverse(Level_GetCollisionHitProp(), (s32)(u64)&shard_mtx, 0);

                        for (shard_idx = 0; shard_idx < 8; shard_idx++) {
                            CollisionAxisBounds * bnd = &Level_GetCollisionHitProp()->prop_def->bounds;
                            Vec3f local_pt;
                            local_pt.x = Random_Float(bnd->max_x - bnd->min_x) + bnd->min_x;
                            local_pt.y = Random_Float(bnd->max_y - bnd->min_y) + bnd->min_y;
                            local_pt.z = Random_Float(bnd->max_z - bnd->min_z) + bnd->min_z;
                            Math_Matrix3x3RotateVec3InPlace(&shard_mtx, &local_pt);
                            shard_pos.x = local_pt.x + Level_GetCollisionHitProp()->pos.x;
                            shard_pos.y = local_pt.y + Level_GetCollisionHitProp()->pos.y;
                            shard_pos.z = local_pt.z + Level_GetCollisionHitProp()->pos.z;
                            Vfx_SpawnDebrisBurst(proj_actor, &shard_pos.x, &down_dir, 1.0f, TwineRandom_Range(4U) + 4U);
                        }
                    }
                    fade_room->room_flags_58 = (fade_room->room_flags_58 & 0xFFFF0003U) |
                                               ((((fade_room->room_flags_58 >> 2) & 0x3FFFU) | 0x100U) << 2);
                }

                if ((Level_GetCollisionHitProp()->flags & 0x20U) != 0U) {
                    Matrix3x3 trail_mtx;
                    Vec3f trail_vel;
                    Matrix_BuildRotationAndInverse(Level_GetCollisionHitProp(), (s32)(u64)&trail_mtx, 0);
                    Math_Matrix3x3RotateVec3(&trail_mtx, &hit_normal, &trail_vel);
                    Vfx_SpawnTrailParticle(&hit_pos.x, &trail_vel, NULL, 0x13);
                    Level_GetCollisionHitProp()->flags &= ~0x20U;
                }
            }

            if ((decal_id != -1) && (gStageMenu_BootConfig == 0) && ((Level_GetCollisionHitActor() != NULL) || (Level_GetCollisionHitProp() != NULL))) {
                SurfaceDecalNode * mark = Particle_AllocNode();
                if (mark != NULL) {
                    Vec3f mark_n;
                    f32 horiz;

                    mark->target_actor = NULL;
                    mark->pos = hit_pos;
                    ModelAsset_SetVisualEntry(mark, decal_id, 0x1B);

                    if (Level_GetCollisionHitProp() != NULL) {
                        Vec3f local_n;
                        local_n = hit_normal;
                        if (((Level_GetCollisionHitProp()->flags_5C >> 23) & 0x2U) != 0U) {
                            Matrix3x3 mtx;
                            Matrix_BuildRotationAndInverse(Level_GetCollisionHitProp(), (s32)(u64)&mtx, 0);
                            Math_Matrix3x3RotateVec3(&mtx, &local_n, &mark_n);
                        } else {
                            mark_n = local_n;
                        }
                        horiz = Math_SqrtfSafe((mark_n.x * mark_n.x) + (mark_n.z * mark_n.z));
                        mark->pitch = -(Math_Atan2Fast(mark_n.y, horiz) * 651.8986206f);
                        mark->yaw = Math_Atan2Fast(mark_n.x, mark_n.z) * 651.8986206f;
                        mark->flags = 0;
                        ListNode_LinkOffset8(mark, proj_actor->room);
                    }

                    if (Level_GetCollisionHitActor() != NULL) {
                        Vec3f neg_rot;
                        s16 angles[3];
                        Matrix3x3 actor_mtx;

                        horiz = Math_SqrtfSafe((hit_normal.x * hit_normal.x) + (hit_normal.z * hit_normal.z));
                        mark->pitch = -(Math_Atan2Fast(hit_normal.y, horiz) * 651.8986206f);
                        mark->yaw = Math_Atan2Fast(hit_normal.x, hit_normal.z) * 651.8986206f;
                        mark->flags = 0;
                        (void)neg_rot;

                        angles[0] = (s16)(-Level_GetCollisionHitActor()->rot.x);
                        angles[1] = (s16)(-Level_GetCollisionHitActor()->rot.y);
                        angles[2] = (s16)(-Level_GetCollisionHitActor()->rot.z);
                        Math_Matrix3x3FromEulerYXZ(angles, &actor_mtx);
                        mark->pos.x -= Level_GetCollisionHitActor()->pos.x;
                        mark->pos.y -= Level_GetCollisionHitActor()->pos.y;
                        mark->pos.z -= Level_GetCollisionHitActor()->pos.z;
                        Math_Matrix3x3TransformVec3InPlace(&actor_mtx, &mark->pos);
                        ListNode_InsertBeforeOffset8(mark, Level_GetCollisionHitActor());
                    }
                }
            }

            {
                Vec3f bounce_normal = hit_normal;
                Vec3f prev_dir = proj->dir;
                Vec3f reflect_dir;
                Vec3f reflect_norm;
                f32 dot2;
                Matrix3x3 reflect_mtx;

                if ((Level_GetCollisionHitProp() != NULL) && (((Level_GetCollisionHitProp()->flags_5C >> 23) & 0x2U) != 0U)) {
                    Matrix_BuildRotationAndInverse(Level_GetCollisionHitProp(), (s32)(u64)&reflect_mtx, 0);
                    Math_Matrix3x3RotateVec3InPlace(&reflect_mtx, &bounce_normal);
                }

                dot2 = 2.0f * ((bounce_normal.x * prev_dir.x) + (bounce_normal.y * prev_dir.y) + (bounce_normal.z * prev_dir.z));
                reflect_dir.x = prev_dir.x - (dot2 * bounce_normal.x);
                reflect_dir.y = prev_dir.y - (dot2 * bounce_normal.y);
                reflect_dir.z = prev_dir.z - (dot2 * bounce_normal.z);

                next_pos.x = hit_pos.x + (hit_normal.x * 0.01f);
                next_pos.y = hit_pos.y + (hit_normal.y * 0.01f);
                next_pos.z = hit_pos.z + (hit_normal.z * 0.01f);
                proj->prev_pos = hit_pos;
                Vec3_ToPitchYawApprox(&proj_actor->rot, reflect_dir.x, reflect_dir.y, reflect_dir.z);
                proj_actor->rot.x = -proj_actor->rot.x;

                Vec3_Normalize(&reflect_norm, &bounce_normal);
                Vec3_Normalize(&reflect_dir, &reflect_dir);
                {
                    f32 scale = ((reflect_norm.x * reflect_dir.x) + (reflect_norm.y * reflect_dir.y) + (reflect_norm.z * reflect_dir.z)) + 1.0f;
                    if ((proj->def->flags_64 & 0x2000U) != 0U) {
                        scale *= 0.5f;
                    } else {
                        scale = 0.0f;
                    }
                    proj->dir.x = reflect_dir.x * scale;
                    proj->dir.y = reflect_dir.y * scale;
                    proj->dir.z = reflect_dir.z * scale;
                }

                if (Level_GetCollisionHitProp() != NULL) {
                    s32 max_debris = (gStageMenu_BootConfig != 0) ? 4 : 8;
                    s32 max_sparks = (gStageMenu_BootConfig != 0) ? 2 : 6;
                    s32 max_chips = (gStageMenu_BootConfig != 0) ? 1 : 3;

                    if ((Level_GetCollisionHitProp()->flags & 0x4U) != 0U) {
                        Vfx_SpawnDebrisBurst(proj_actor, &next_pos.x, &bounce_normal, 1.0f, (u32)max_debris + TwineRandom_Range((u32)max_debris));
                    }
                    if ((Level_GetCollisionHitProp()->flags & 0x1U) != 0U) {
                        Vfx_SpawnSparkBurst(proj_actor, &next_pos.x, 6.0f, TwineRandom_Range((u32)max_chips), 0x13, 0x1B);
                    }
                    if ((Level_GetCollisionHitProp()->flags & 0x8U) != 0U) {
                        Vfx_SpawnSparkBurst(proj_actor, &next_pos.x, 6.0f, TwineRandom_Range((u32)max_sparks), 0x15, 0x1B);
                    }
                    if ((Level_GetCollisionHitProp()->flags & 0x10U) != 0U) {
                        Vfx_SpawnSparkBurst(proj_actor, &next_pos.x, 6.0f, TwineRandom_Range((u32)max_sparks), 0x14, 0x1B);
                        if (TwineRandom_Range(2U) == 0U) {
                            Vfx_SpawnDebrisBurst(proj_actor, &next_pos.x, &bounce_normal, 1.0f, 2U + TwineRandom_Range(2U));
                        }
                    }
                    if ((Level_GetCollisionHitProp()->flags & 0x40U) != 0U) {
                        Vfx_SpawnSparkBurst(proj_actor, &next_pos.x, 6.0f, TwineRandom_Range((u32)max_chips), 0x12, 0x1B);
                        {
                            void * sfx_pos = &next_pos;
                            if (TwineRandom_Range(0x10U) == 0U) {
                                Sfx_PlayBulletImpact(sfx_pos);
                            } else {
                                Sfx_PlayBulletRicochet(sfx_pos);
                            }
                        }
                    }
                } else if (Level_GetCollisionHitActor() != NULL) {
                    s32 max_debris = (gStageMenu_BootConfig != 0) ? 4 : 8;
                    s32 max_sparks = (gStageMenu_BootConfig != 0) ? 2 : 6;
                    s32 max_chips = (gStageMenu_BootConfig != 0) ? 1 : 3;

                    if ((Level_GetCollisionHitActor()->flags_5C & 0x4U) != 0U) {
                        Vfx_SpawnDebrisBurst(proj_actor, &next_pos.x, &bounce_normal, 1.0f, (u32)max_debris + TwineRandom_Range((u32)max_debris));
                    }
                    if ((Level_GetCollisionHitActor()->flags_5C & 0x1U) != 0U) {
                        Vfx_SpawnSparkBurst(proj_actor, &next_pos.x, 6.0f, TwineRandom_Range((u32)max_chips), 0x13, 0x1B);
                    }
                    if ((Level_GetCollisionHitActor()->flags_5C & 0x8U) != 0U) {
                        Vfx_SpawnSparkBurst(proj_actor, &next_pos.x, 6.0f, TwineRandom_Range((u32)max_sparks), 0x15, 0x1B);
                    }
                    if ((Level_GetCollisionHitActor()->flags_5C & 0x10U) != 0U) {
                        Vfx_SpawnSparkBurst(proj_actor, &next_pos.x, 6.0f, TwineRandom_Range((u32)max_sparks), 0x14, 0x1B);
                        if (TwineRandom_Range(4U) == 0U) {
                            Vfx_SpawnDebrisBurst(proj_actor, &next_pos.x, &bounce_normal, 1.0f, 2U + TwineRandom_Range(2U));
                        }
                    }
                    if ((Level_GetCollisionHitActor()->flags_5C & 0x40U) != 0U) {
                        Vfx_SpawnSparkBurst(proj_actor, &next_pos.x, 6.0f, TwineRandom_Range((u32)max_chips), 0x12, 0x1B);
                        {
                            void * sfx_pos = &next_pos;
                            if (TwineRandom_Range(0x10U) == 0U) {
                                Sfx_PlayBulletImpact(sfx_pos);
                            } else {
                                Sfx_PlayBulletRicochet(sfx_pos);
                            }
                        }
                    }
                }

                if ((proj->def->flags_64 & 0x8U) != 0U) {
                    u32 chance = 12U;
                    if ((Level_GetCollisionHitProp() != NULL) && ((Level_GetCollisionHitProp()->flags & 0x4U) != 0U)) {
                        chance = 2U;
                    }
                    if (TwineRandom_Range(chance) == 0U) {
                        proj->prev_pos = hit_pos;
                        Vec3_ToPitchYawApprox(&proj_actor->rot, proj->dir.x, proj->dir.y, proj->dir.z);
                        proj_actor->rot.x = -proj_actor->rot.x;
                        {
                            void * sfx_pos = &hit_pos;
                            Sfx_PlayPickupCollect(sfx_pos);
                        }
                        proj->flags_24 |= 0x80000U;
                        proj->flags_28 |= 0x20000000U;
                        return;
                    }
                }
            }
            proj_actor->sub_state = 2;
            return;
        } else if (hit_kind == 2) {
            u32 def_flags64 = proj->def->flags_64;
            Vec3f spark_pos;
            Vec3f spark_rot;

            hit_target->state_flags |= proj->flags_28;
            if ((def_flags64 & 0x20U) == 0U) {
                if ((def_flags64 & 0x200U) != 0U) {
                    hit_target->state_flags |= 0x42U;
                } else if ((def_flags64 & 0x400U) != 0U) {
                    hit_target->state_flags |= 0x80U;
                } else if ((def_flags64 & 0x800U) != 0U) {
                    hit_target->state_flags |= 0x100U;
                } else if ((def_flags64 & 0x1U) != 0U) {
                    hit_target->state_flags |= 0x2U;
                }
            }
            hit_target->state_flags |= proj->flags_28;

            spark_rot.x = (f32)TwineRandom_Range(0x1000U);
            spark_rot.y = (f32)TwineRandom_Range(0x1000U);
            spark_rot.z = (f32)TwineRandom_Range(0x1000U);
            spark_pos.x = actor_hit_pos.x - (proj->dir.x * 0.35f);
            spark_pos.y = actor_hit_pos.y - (proj->dir.y * 0.35f);
            spark_pos.z = actor_hit_pos.z - (proj->dir.z * 0.35f);
            Vfx_SpawnBillboard(
                proj_actor->room,
                &spark_pos.x,
                &spark_rot,
                NULL,
                2.0f,
                1.1f,
                8,
                0x1BU,
                0x17U,
                0xFFC800FFU,
                0x80808040U);

            if (hit_target->actor_type == 1) {
                ActorPoseState * pose = hit_target->extra_state;
                Vec3_Copy(&proj->prev_pos, &pose->bone_world_pos);
                if ((proj->flags_28 & 0x20000000U) == 0U) {
                    ProjectileDef * def = proj->def;
                    f32 dmg = def->blast_radius - (def->damage * (proj->distance_traveled / def->lifetime));
                    pose->blast_damage_60 += dmg;
                }
                pose->hit_sub_id_64 = (s32)(proj->def->type & 0xFFU);
                if (pose->blast_damage_60 < 0.0f) {
                    pose->blast_damage_60 = 0.0f;
                }
                pose->blast_attacker_68 = Portal_PackFlagsAsPtr(proj->flags_24);
                if (((hit_target->state_flags & 0x42U) == 2U) && ((proj->flags_24 & 0x82000U) == 0U)) {
                    gSaveData_ResetPlayerProfile_State_8 += 1;
                }
            } else if ((hit_target->actor_type != 0) && (hit_target->actor_type < 4) && (gGame_MainLoopTick_Buffer_5[0] != 0)) {
                ActorPoseState * pose = hit_target->extra_state;
                Vec3_Copy(&proj->prev_pos, &pose->blast_pos_1A0);
                if ((proj->flags_28 & 0x20000000U) == 0U) {
                    ProjectileDef * def = proj->def;
                    f32 dmg = def->blast_radius - (def->damage * (proj->distance_traveled / def->lifetime));
                    pose->blast_damage_1B0 += dmg;
                }
                pose->blast_sub_id_1B4 = (s32)(proj->def->type & 0xFFU);
                if (pose->blast_damage_1B0 < 0.0f) {
                    pose->blast_damage_1B0 = 0.0f;
                }
                pose->blast_attacker_1B8 = Portal_PackFlagsAsPtr(proj->flags_24);
            }
            proj_actor->sub_state = 2;
            return;
        }
    }

    if (proj->def->sfx_id != 0U) {
        Sfx_UpdateLooping3DSound(proj_actor, &proj->sfx_handle);
    }

    if (((proj->def->flags_60 & 0x8U) != 0U) && (proj->player_slot != -1)) {
        Vec3f aim_delta;
        aim_delta.x = Level_GetPlayerAimTargetPos()[proj->player_slot].x - proj_actor->pos.x;
        aim_delta.y = Level_GetPlayerAimTargetPos()[proj->player_slot].y - proj_actor->pos.y;
        aim_delta.z = Level_GetPlayerAimTargetPos()[proj->player_slot].z - proj_actor->pos.z;

        if (proj_actor->homing_locked == 0) {
            f32 horiz = Vec2_LengthApprox(aim_delta.x, aim_delta.z);
            f32 target_yaw = -(Math_Atan2Fast(aim_delta.y, horiz) * 651.8986206f);
            f32 target_pitch = Math_Atan2Fast(aim_delta.x, aim_delta.z) * 651.8986206f;
            f32 cos_p;
            f32 sin_p;
            f32 cos_y;
            f32 sin_y;

            proj_actor->rot.y -= (f32)Angle_Diff12Bit((s32)target_yaw, (s32)proj_actor->rot.y) * 0.1f;
            proj_actor->rot.x -= (f32)Angle_Diff12Bit((s32)(-target_pitch), (s32)proj_actor->rot.x) * 0.1f;
            (void)Math_CosBinaryAngle(proj_actor->rot.y);
            cos_p = Math_CosBinaryAngle(proj_actor->rot.y);
            sin_p = Math_SinBinaryAngle(proj_actor->rot.y);
            cos_y = Math_CosBinaryAngle(proj_actor->rot.x);
            sin_y = Math_SinBinaryAngle(proj_actor->rot.x);
            proj->dir.x = sin_y * cos_p;
            proj->dir.y = -cos_y;
            proj->dir.z = Math_SinBinaryAngle(proj_actor->rot.x) * sin_p;

            if (Vec3_LengthApprox(aim_delta.x, aim_delta.y, aim_delta.z) < 2.0f) {
                proj_actor->homing_locked = 1;
            }
        }
    }

    if (proj->tracer_camera_actor != NULL) {
        Vec3f cam_pos = proj_actor->pos;
        cam_pos.x -= proj->dir.x * 0.2f;
        cam_pos.y -= proj->dir.y * 0.2f;
        cam_pos.z -= proj->dir.z * 0.2f;
        Level_GetPlayerCamera2()->rot_rad.x = proj_actor->rot.x * 0.0015339808f;
        Level_GetPlayerCamera2()->rot_rad.y = proj_actor->rot.y * 0.0015339808f;
        Level_GetPlayerCamera2()->rot_rad.z = (proj_actor->rot.z * 0.0015339808f) + 3.14159274f;
        Level_GetPlayerCamera2()->pos = cam_pos;
    }

    if (portal_room != NULL) {
        void * portal_decal_out = NULL;
        u32 flags64 = proj->def->flags_64;
        portal_room = Surface_ResolveBulletImpact(
            (s8)((flags64 & 0x1BC3U) != 0U),
            (s8)((flags64 & 0x13C2U) != 0U),
            start_room,
            &proj_actor->pos.x,
            &next_pos.x,
            &hit_pos.x,
            &portal_decal_out);
        if (portal_room != NULL) {
            void * portal_room_head = portal_room;
            next_pos = hit_pos;
            next_pos.x += proj->dir.x * 0.01f;
            next_pos.y += proj->dir.y * 0.01f;
            next_pos.z += proj->dir.z * 0.01f;
            Vec3_Distance(&proj_actor->pos, &next_pos);
            ListNode_Unlink(proj_actor);
            ListNode_InsertIntoRoomList(proj_actor, portal_room_head);
            proj_actor->room = portal_room;
        }
    }

    proj_actor->pos = next_pos;
}
