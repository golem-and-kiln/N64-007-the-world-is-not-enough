/* Modular unit level/surface_queries: Surface_SpawnExplosionSparks, Surface_ApplyHitImpact, Surface_DamageProp and helpers. */

#include "game_api.h"
#include "level/portal_and_collision.h"

void Surface_SpawnExplosionSparks(f32 damage, void * actor, void * hit_pos) {
    WorldActor * origin_actor = actor;
    WorldRoom * cur_room = origin_actor->room;
    RoomNeighborNode * neighbor;

    if (cur_room == NULL) {
        return;
    }

    neighbor = cur_room->mesh_hdr->neighbor_rooms;
    while (cur_room != NULL) {
        RoomPropCursor cursor;
        cursor.room = cur_room;

        while (cursor.prop != NULL) {
            PortalStaticProp * prop = cursor.prop;

            if (((prop->flags & 0x2U) != 0U) &&
                (Vec3_DistanceApprox(hit_pos, &prop->origin) < damage) &&
                (prop->prop_def != NULL)) {
                RoomPropCursor prev_cursor;
                Vec3f unused_normal;

                Decal_FreeChain(prop->decal_list);
                prev_cursor.room = prop->room;
                while (prev_cursor.prop != NULL) {
                    if (prev_cursor.prop->next == prop) {
                        prev_cursor.prop->next = prop->next;
                        break;
                    }
                    prev_cursor.prop = prev_cursor.prop->next;
                }

                Decal_ComputeSurfaceNormal((s32)(u64)&prop->origin, hit_pos, 5.0f);
                (void)unused_normal;
                Decal_PlaceOrientedMark(
                    prop->prop_def,
                    cur_room,
                    (s32)(u64)&prop->origin,
                    prop->rot_rad.x * 651.8986206f,
                    prop->rot_rad.y * 651.8986206f,
                    prop->rot_rad.z * 651.8986206f,
                    1,
                    1);
                {
                    void * sfx_pos = hit_pos;
                    Sfx_PlayBulletImpact(sfx_pos);
                }
                prop->flags = 0U;
            }
            cursor.prop = prop->next;
        }

        if (neighbor != NULL) {
            cur_room = neighbor->room;
            neighbor = neighbor->next;
        } else {
            cur_room = NULL;
        }
    }
}

void Surface_ApplyHitImpact(
    void * hit_actor,
    f32 damage,
    f32 radius,
    void * room,
    void * hit_pos,
    s32 hit_flags,
    void * attacker
) {
    WorldActor * origin_actor = room;
    ProjectileDef * proj_def = hit_actor;
    WorldRoom * cur_room = origin_actor->room;
    RoomNeighborNode * neighbor;

    if (cur_room == NULL) {
        return;
    }

    neighbor = cur_room->mesh_hdr->neighbor_rooms;
    if (proj_def != NULL) {
        void * room_list = neighbor;
        Actor_BroadcastFlagToNearbyRooms(cur_room, room_list, (s32)proj_def->alert_actor_type, 0x10000);
    }

    Surface_SpawnExplosionSparks(radius * 4.0f, origin_actor, hit_pos);

    while (cur_room != NULL) {
        WorldActor * actor = cur_room->actors_head;

        while (actor != NULL) {
            actor->state_flags |= 0x10000U;
            if (actor->actor_type == 0x4B) {
                actor->state_flags |= 0x1U;
            }

            if ((actor->flags_58 & 0x400U) != 0U) {
                f32 dist = Vec3_DistanceApprox(hit_pos, &actor->pos);

                if (dist < radius) {
                    f32 falloff = 1.0f - (dist / radius);

                    if ((u32)(actor->actor_type - 2) < 2U) {
                        ActorPoseState * pose = actor->extra_state;
                        f32 dmg_scale = (gStageMenu_BootConfig != 0) ? damage : (damage * 0.25f);
                        f32 scaled_dmg = falloff * dmg_scale;

                        actor->state_flags = (u32)hit_flags;
                        pose->hit_zone_flags_18C = (pose->hit_zone_flags_18C & ~0xF000U) | 0x7000U;
                        Vec3_Copy(hit_pos, &pose->blast_pos_1A0);
                        pose->blast_damage_1B0 += scaled_dmg;
                        pose->blast_sub_id_1B4 = 0;
                        pose->blast_attacker_1B8 = attacker;
                        if (proj_def != NULL) {
                            pose->blast_sub_id_1B4 = (s32)(proj_def->type & 0xFFU);
                        }

                        if ((u32)(origin_actor->actor_type - 6) < 2U) {
                            ProjectileState * origin_proj = origin_actor->extra_state;
                            pose->shooter_or_filter = (s32)origin_proj->flags_24;
                        }
                    }

                    if ((actor->actor_type == 1) && (actor->sub_state != 0x27)) {
                        ActorPoseState * pose = actor->extra_state;
                        actor->state_flags = (u32)hit_flags;
                        pose->hit_zone_flags_88 = (pose->hit_zone_flags_88 & ~0x1E0000U) | 0xE0000U;
                        Vec3_Copy(hit_pos, &pose->bone_world_pos);
                        pose->blast_damage_60 += damage;
                        pose->hit_sub_id_64 = 0;
                        pose->blast_attacker_68 = attacker;
                        if (proj_def != NULL) {
                            pose->hit_sub_id_64 = (s32)(proj_def->type & 0xFFU);
                        }
                    }
                }
            }

            if ((actor->flags_5C & 0x2U) != 0U) {
                actor->state_flags |= 0x1U;
                if (actor->prop_def != NULL) {
                    Decal_ComputeSurfaceNormal((s32)(u64)&actor->pos, hit_pos, 5.0f);
                    Decal_PlaceOrientedMark(
                        actor->prop_def,
                        cur_room,
                        (s32)(u64)&actor->pos,
                        actor->rot.y,
                        actor->rot.z,
                        actor->rot.x,
                        1,
                        1);
                    {
                        void * sfx_pos = hit_pos;
                        Sfx_PlayBulletImpact(sfx_pos);
                    }
                }
            }

            actor = actor->next_in_room;
        }

        if (neighbor != NULL) {
            cur_room = neighbor->room;
            neighbor = neighbor->next;
        } else {
            cur_room = NULL;
        }
    }
}

void Surface_DamageProp(void * room, void ** prop, void * hit_pos, f32 damage, void * attacker) {
    WorldRoom * cur_room = room;
    void * prop_ptr = prop;
    PortalStaticProp * target_prop = prop_ptr;

    if ((target_prop->flags & 0x300000U) == 0U) {
        return;
    }

    target_prop->health -= damage;
    if (target_prop->health >= 0.0f) {
        return;
    }

    if ((target_prop->flags & 0x100000U) != 0U) {
        RoomPropCursor cursor;

        Decal_FreeChain(target_prop->decal_list);
        cursor.room = target_prop->room;
        while (cursor.prop != NULL) {
            if (cursor.prop->next == target_prop) {
                cursor.prop->next = target_prop->next;
                break;
            }
            cursor.prop = cursor.prop->next;
        }
    } else {
        u32 packed = target_prop->prop_def->packed_model_id;
        s32 next_entry = (s32)((packed >> 4) & 0xFFFFU) + 1;
        s32 bank_idx = (s32)(packed >> 20);
        target_prop->prop_def = (RoomStaticPropDef *)(u64)ModelAsset_GetEntry(next_entry, bank_idx);
    }

    target_prop->flags = (target_prop->flags & ~0x300000U) | 0x200U;
    Vfx_SpawnExplosion(cur_room, hit_pos, 0.5f, 1);
    Surface_ApplyHitImpact(
        NULL,
        250.0f,
        (target_prop->prop_def->radius * 2.0f) + 4.0f,
        cur_room,
        hit_pos,
        0x20,
        attacker);
}

void Surface_DamageActor(void * actor, void * hit_pos, f32 damage, void * attacker) {
    WorldActor * target = actor;

    if ((target->flags_5C & 0x300000U) == 0U) {
        return;
    }

    target->health -= damage;
    if (target->health >= 0.0f) {
        return;
    }

    Decal_FreeChain(target->decal_list);
    if ((target->flags_5C & 0x100000U) != 0U) {
        target->state_flags |= 0x1U;
    } else {
        u32 packed = target->prop_def->packed_model_id;
        s32 next_entry = (s32)((packed >> 4) & 0xFFFFU) + 1;
        s32 bank_idx = (s32)(packed >> 20);
        ModelAsset_AttachToActor(target, next_entry, bank_idx);
    }

    target->flags_5C = (target->flags_5C & ~0x300000U) | 0x200U;
    Vfx_SpawnExplosion(target, hit_pos, 0.5f, 1);
    Surface_ApplyHitImpact(
        NULL,
        250.0f,
        (target->radius * 2.0f) + 4.0f,
        target,
        hit_pos,
        0x20,
        attacker);
}

void Surface_PropagateBlastDamage(void * origin_actor, void * attacker) {
    WorldActor * origin = origin_actor;
    WorldRoom * cur_room = origin->room;
    f32 best_actor_dist = 4.0f;
    f32 best_prop_dist = 4.0f;
    PortalStaticProp * best_prop = NULL;
    WorldActor * best_actor = NULL;
    RoomNeighborNode * neighbor;

    if (cur_room == NULL) {
        return;
    }

    neighbor = cur_room->mesh_hdr->neighbor_rooms;
    while (cur_room != NULL) {
        WorldActor * actor = cur_room->actors_head;
        RoomPropCursor cursor;

        while (actor != NULL) {
            if ((actor->flags_5C & 0x100000U) != 0U) {
                f32 dist = Vec3_DistanceApprox(attacker, &actor->pos);
                if (dist < best_actor_dist) {
                    best_actor_dist = dist;
                    best_actor = actor;
                }
            }
            actor = actor->next_in_room;
        }

        cursor.room = cur_room;
        while (cursor.prop != NULL) {
            PortalStaticProp * prop = cursor.prop;
            if ((prop->flags & 0x100000U) != 0U) {
                f32 dist = Vec3_DistanceApprox(attacker, &prop->pos);
                if (dist < best_prop_dist) {
                    best_prop_dist = dist;
                    best_prop = prop;
                }
            }
            cursor.prop = prop->next;
        }

        if (neighbor != NULL) {
            cur_room = neighbor->room;
            neighbor = neighbor->next;
        } else {
            cur_room = NULL;
        }
    }

    if (best_prop != NULL) {
        void * prop_handle = best_prop;
        Surface_DamageProp(origin, prop_handle, &best_prop->pos, 100.0f, NULL);
    }
    if (best_actor != NULL) {
        Surface_DamageActor(best_actor, &best_actor->pos, 100.0f, NULL);
    }
}

void * Surface_ResolveBulletImpact(
    s8 spawn_decal,
    s8 spawn_fx,
    void * room,
    f32 * hit_pos,
    void * target_actor,
    f32 * hit_normal,
    void ** out_decal
) {
    WorldRoom * cur_room = room;
    f32 * seg_end = target_actor;
    f32 * out_hit_pos = hit_normal;
    Vec3f delta;
    Vec3f ray_dir;
    f32 best_t;
    RoomNeighborNode * node;

    *out_decal = NULL;
    if (cur_room == NULL) {
        return NULL;
    }

    cur_room->mesh_hdr->frame_stamp = gCamera_RenderSceneForViewport_Counter;
    delta.x = seg_end[0] - hit_pos[0];
    delta.y = seg_end[1] - hit_pos[1];
    delta.z = seg_end[2] - hit_pos[2];
    best_t = Vec3_Normalize(&ray_dir, &delta);

    node = cur_room->mesh_hdr->neighbor_rooms;
    while (node != NULL) {
        WorldRoom * neighbor_room = node->room;
        PortalStaticProp * prop = node->bounds_prop;

        if (neighbor_room->mesh_hdr->frame_stamp != gCamera_RenderSceneForViewport_Counter) {
            RoomStaticPropDef * prop_def = prop->prop_def;

            if (prop_def != NULL) {
                u16 tri_count = prop_def->tri_count;
                u16 tri_idx;

                for (tri_idx = 0U; tri_idx < tri_count; tri_idx++) {
                    Vec3f * verts = prop_def->vertices;
                    u32 i0;
                    u32 i1;
                    u32 i2;
                    f32 hit_t;

                    if ((prop_def->mesh_flags & 0x4U) != 0U) {
                        u16 * indices16 = prop_def->indices;
                        u32 base = (u32)tri_idx * 3U;
                        i0 = indices16[base];
                        i1 = indices16[base + 1U];
                        i2 = indices16[base + 2U];
                    } else {
                        u8 * indices8 = prop_def->indices;
                        u32 base = (u32)tri_idx * 3U;
                        i0 = indices8[base];
                        i1 = indices8[base + 1U];
                        i2 = indices8[base + 2U];
                    }

                    if ((Collision_IntersectSegmentTriangleNoCull(
                            hit_pos,
                            &ray_dir.x,
                            &verts[i0],
                            &verts[i1],
                            &verts[i2],
                            &hit_t) & 0xFF) != 0) {
                        if ((hit_t >= 0.0f) && (hit_t <= best_t)) {
                            if (out_hit_pos != NULL) {
                                out_hit_pos[0] = hit_pos[0] + (hit_t * ray_dir.x);
                                out_hit_pos[1] = hit_pos[1] + (hit_t * ray_dir.y);
                                out_hit_pos[2] = hit_pos[2] + (hit_t * ray_dir.z);
                                if (((node->flags_26 & 0x1000U) != 0U) && (spawn_decal != 0)) {
                                    Plane4f local_plane = node->plane;
                                    Decal_SpawnBulletHole(cur_room, out_hit_pos, &local_plane.nx, node);
                                    if ((spawn_fx != 0) || (TwineRandom_Range(4U) == 0U)) {
                                        Decal_SpawnImpactEffect(node, out_hit_pos, (s32)(u64)cur_room);
                                    }
                                }
                            }
                            *out_decal = node;
                            return node->room;
                        }
                    }
                }
            }
        }
        node = node->next;
    }

    return NULL;
}
