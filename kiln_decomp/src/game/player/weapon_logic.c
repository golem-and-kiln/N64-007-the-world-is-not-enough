/* Modular unit player/weapon_logic: Weapon_ResetPlayerSlots, Weapon_SpawnDroppedFromActor, Weapon_ResolveBaseId and helpers. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void Weapon_ResetPlayerSlots(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    PlayerRig *rig = player_actor->rig;

    Player_EquipWeaponBySlot(0, state);
    Player_EquipSecondaryBySlot(0, state);
    if (rig->equipped_weapon >= 0x27) {
        rig->equipped_weapon = (s8)state->saved_weapon;
    }
}

void *Weapon_SpawnDroppedFromActor(void *actor, s32 unused_slot, u16 weapon_id) {
    PropActor *owner = actor;
    u16 resolved_id = weapon_id;

    (void)unused_slot;
    if ((resolved_id != 0U) && (resolved_id < 0x27U)) {
        const PlayerWeaponConfig *wpn_cfg = Player_GetWeaponConfig((s32)resolved_id);

        while ((wpn_cfg->flags & 0x8000U) == 0U) {
            resolved_id -= 1U;
            wpn_cfg = Player_GetWeaponConfig((s32)resolved_id);
        }
        if ((wpn_cfg->model_id != -1) && !((gStageMenu_BootConfig != 0) && (resolved_id == 0x26U))) {
            PropActor *drop = Actor_AllocAndInsertHead(0x34, 0, 0);

            if (drop != NULL) {
                PlayerRig *rig = owner->rig;
                PlayerBoneData *bones_a = rig->bones_a;
                PlayerBoneData *bones_b = rig->bones_b;
                f32 dx = bones_a->muzzle_offset.x - bones_b->muzzle_offset.x;
                f32 dy = bones_a->muzzle_offset.y - bones_b->muzzle_offset.y;
                f32 dz = bones_a->muzzle_offset.z - bones_b->muzzle_offset.z;
                PickupState *drop_state = drop->extra_state;
                Vec3f sweep_hit;
                f32 muzzle_dist;

                drop->color_r = owner->color_r;
                drop->color_g = owner->color_g;
                drop->color_b = owner->color_b;
                drop->actor_type = PLAYER_ACTOR_TYPE_PICKUP;
                Math_Atan2Fast(dx, dz);
                drop->prev_pos = owner->pos;
                muzzle_dist = Vec3_Distance(&owner->pos, &bones_a->muzzle_offset);
                if ((Collision_SweepRoomGeometry(Player_GetCollisionTriTestFn(), owner->room, &owner->pos.x, &bones_a->muzzle_offset.x, &sweep_hit, muzzle_dist, NULL, 1U, 0) & 0xFF) != 0) {
                    drop->pos = owner->pos;
                } else {
                    drop->pos = owner->rig->bones_a->muzzle_offset;
                }
                drop_state->vel.x = 0.0f;
                drop_state->vel.y = 0.0f;
                drop_state->vel.z = 0.0f;
                drop_state->despawn_timer = 0xE10;
                drop_state->pickup_cooldown = 0U;
                drop_state->respawn_flag = 0U;
                drop_state->world_flag = 0U;
                drop_state->item_category = PICKUP_CAT_WEAPON;
                drop_state->item_id = resolved_id;
                drop_state->ammo_or_obj = 0U;
                drop_state->stage_flag_id = 0U;
                drop_state->dropped_flag = 1U;
                drop_state->floor_y = owner->rig->ground_y;
                Vec3_ToPitchYawLength(&drop->rot, dx, dy, dz);
                drop->sub_state = 0;
                ModelAsset_AttachToActor(drop, (s32)wpn_cfg->model_id, (s32)wpn_cfg->bank_id);
                drop->scale = 0.015625f;
                drop->flags_5C |= 0x400U;
                Player_InsertIntoRoomList(drop, owner->room);
                owner->render_flags |= 1U;
                return drop;
            }
        }
    }
    return NULL;
}

s32 Weapon_ResolveBaseId(s16 weapon_id) {
    s16 resolved = weapon_id;
    const PlayerWeaponConfig *cfg = Player_GetWeaponConfig((s32)resolved);

    if (cfg->dual_offset != 0) {
        s16 base_id = (s16)cfg->base_weapon_id;

        if (cfg->ammo_type == Player_GetWeaponConfig((s32)base_id)->ammo_type) {
            resolved = base_id;
        }
    }
    return (s32)resolved;
}

s32 Weapon_GetAmmoFlags(void *player_state, s16 weapon_id) {
    PlayerState *state = player_state;
    s32 base_id = Weapon_ResolveBaseId(weapon_id);

    return (s32)state->weapons[base_id].clip_ammo;
}

s32 Weapon_HasAmmoAvailable(void *player_state, s16 weapon_id) {
    PlayerState *state = player_state;
    u8 ammo_type = Player_GetWeaponConfig((s32)weapon_id)->ammo_type;

    if ((state->ammo_counts[ammo_type] == 0U) && ((Weapon_GetAmmoFlags(state, weapon_id) & 0xFFFF) == 0)) {
        return (ammo_type == 0U) ? 1 : 0;
    }
    return 1;
}

s32 Weapon_GetDefaultClipSize(u32 weapon_id) {
    f32 zoom_fov = Player_GetWeaponConfig((s32)weapon_id)->zoom_fov;

    if (weapon_id == 0x24U) {
        zoom_fov = 1.0f;
    }
    return (s32)(zoom_fov * 0.125f) & 0xFF;
}
