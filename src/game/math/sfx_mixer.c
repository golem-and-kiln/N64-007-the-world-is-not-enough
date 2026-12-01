/* Modular unit math/sfx_mixer: Sfx_GetNearestPlayerDistance, Sfx_PlayAtPosById, Sfx_PlayWeaponDryFire and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

static u16 MathUtil_PickRandomSfx(u32 *table_sym, s32 count);
static void MathUtil_PlayRandomSfxAtPos(u16 *world_pos, u32 *table_sym, s32 count);

static u16 MathUtil_PickRandomSfx(u32 *table_sym, s32 count) {
    u16 *table = MathUtil_GetSfxIdTable(table_sym);
    return table[TwineRandom_Range(count)];
}

static void MathUtil_PlayRandomSfxAtPos(u16 *world_pos, u32 *table_sym, s32 count) {
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(world_pos, &cam_idx);
    u16 sfx_id = MathUtil_PickRandomSfx(table_sym, count);
    s32 voice = Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF);
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();

    Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], world_pos, 0.0f);
}

f32 Sfx_GetNearestPlayerDistance(u16 *world_pos, s16 *player_idx_out) {
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();
    f32 min_dist = 65536.0f;
    s16 idx;

    *player_idx_out = 0;
    for (idx = 0; idx < TWINE_MAX_CAMERAS; idx++) {
        TwineCameraListener *cam = cameras[idx];

        if ((cam != NULL) && ((cam->flags & 0x100U) == 0U)) {
            f32 dist = Vec3_DistanceApprox(&cam->pos, world_pos);

            if (dist < min_dist) {
                min_dist = dist;
                *player_idx_out = idx;
            }
        }
    }
    return min_dist;
}

s32 Sfx_PlayAtPosById(s32 sfx_id, u16 *world_pos) {
    u16 masked_id = (u16)(sfx_id & 0xFFFF);
    s16 cam_idx;
    s32 voice;

    if (masked_id == 0U) {
        return 0;
    }

    voice = Sfx_PlayWithAttenuation((s32)masked_id, Sfx_GetNearestPlayerDistance(world_pos, &cam_idx), 0xFF);
    {
        TwinePlayerActor **players = MathUtil_GetPlayers();

        if (world_pos != MathUtil_Vec3fAsPosArg(&players[0]->pos)) {
            TwineCameraListener **cameras = MathUtil_GetCameraListeners();

            Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], world_pos, 0.0f);
        }
    }
    return voice;
}

void Sfx_PlayWeaponDryFire(u16 *world_pos, s32 is_empty) {
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(world_pos, &cam_idx);
    u16 sfx_id;
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();

    if ((is_empty & 0xFF) != 0) {
        sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayWeaponDryFire_Block_1, 4);
    } else {
        sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayWeaponDryFire_Block_2, 4);
    }
    Sfx_UpdateSpatialPanAndVolume(Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF), cameras[(u16)cam_idx], world_pos, 0.0f);
}

void Sfx_PlayGuardAlertLine(void *guard) {
    TwineUtilActor *guard_actor = guard;
    TwineGuardAiData *ai_data = guard_actor->model_or_ai_data;
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(MathUtil_Vec3fAsPosArg(&guard_actor->pos), &cam_idx);
    s32 voice = -1;
    u16 sfx_id = 0U;
    s32 has_sfx = 1;

    switch ((TwineUtilStageId)gAi_ApplyCollisionStep_State) {
    case TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_2:
        sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardAlertLine_Block_5, 9);
        break;
    case TWINE_UTIL_STAGE_COURIER:
        sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardAlertLine_Block_2, 6);
        break;
    case TWINE_UTIL_STAGE_MIDNIGHT_DEPARTURE:
        if (ai_data->model_id == TWINE_MODEL_33) {
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardAlertLine_Block_4, 3);
        } else {
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardAlertLine_Block_3, 7);
        }
        break;
    default:
        switch ((TwineCharacterVoiceModel)ai_data->model_id) {
        case TWINE_MODEL_15:
        case TWINE_MODEL_2D:
        case TWINE_MODEL_2E:
        case TWINE_MODEL_2F:
        case TWINE_MODEL_36:
        case TWINE_MODEL_37:
        case TWINE_MODEL_58:
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardAlertLine_Block_1, 8);
            break;
        case TWINE_MODEL_43:
        case TWINE_MODEL_53:
        case TWINE_MODEL_5A:
        case TWINE_MODEL_64:
        case TWINE_MODEL_68:
        case TWINE_MODEL_69:
        case TWINE_MODEL_6A:
        case TWINE_MODEL_6B:
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardAlertLine_Block_4, 3);
            break;
        default:
            has_sfx = 0;
            break;
        }
        break;
    }

    if (has_sfx != 0) {
        voice = Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF);
    }
    Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], MathUtil_Vec3fAsPosArg(&guard_actor->pos), 0.0f);
}

void Sfx_PlayGuardInvestigateLine(s32 guard_ptr) {
    TwineUtilActor *guard_actor = (OpaquePtr)(uintptr_t)(u32)(guard_ptr);
    u16 *world_pos = MathUtil_Vec3fAsPosArg(&guard_actor->pos);

    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayGuardInvestigateLine_VecBuf, 5);
}

void Sfx_PlayGuardVoiceStub(void) {
}

void Sfx_PlayGuardPanicLine(void *unused_arg, void *guard) {
    TwineUtilActor *guard_actor = guard;
    TwineGuardAiData *ai_data = guard_actor->model_or_ai_data;
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(MathUtil_Vec3fAsPosArg(&guard_actor->pos), &cam_idx);
    u16 sfx_id;

    (void)unused_arg;
    switch ((TwineUtilStageId)gAi_ApplyCollisionStep_State) {
    case TWINE_UTIL_STAGE_KING_RANSOM:
    case TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_1:
    case TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_2:
        if ((ai_data->ai_flags & 0x200000U) != 0U) {
            sfx_id = 0x179U;
        } else {
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardPanicLine_Block_2, 2);
        }
        Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF);
        break;
    case TWINE_UTIL_STAGE_FALLING_OUT:
        if ((ai_data->ai_flags & 0x200000U) != 0U) {
            sfx_id = 0x13EU;
        } else {
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardPanicLine_Block_1, 2);
        }
        Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF);
        break;
    default:
        break;
    }
}

void Sfx_PlayGuardSpotPlayerLine(void *unused_arg, void *guard) {
    TwineUtilActor *guard_actor = guard;
    TwineGuardAiData *ai_data = guard_actor->model_or_ai_data;
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(MathUtil_Vec3fAsPosArg(&guard_actor->pos), &cam_idx);
    u16 sfx_id;

    (void)unused_arg;
    switch ((TwineUtilStageId)gAi_ApplyCollisionStep_State) {
    case TWINE_UTIL_STAGE_KING_RANSOM:
    case TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_1:
    case TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_2:
        if ((ai_data->ai_flags & 0x200000U) != 0U) {
            sfx_id = 0x176U;
        } else {
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardSpotPlayerLine_Block_2, 2);
        }
        Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF);
        break;
    case TWINE_UTIL_STAGE_NIGHT_WATCH:
    case TWINE_UTIL_STAGE_FALLING_OUT:
        if ((ai_data->ai_flags & 0x200000U) != 0U) {
            sfx_id = 0x139U;
        } else {
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayGuardSpotPlayerLine_Block_1, 2);
        }
        Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF);
        break;
    default:
        break;
    }
}

void Sfx_PlayPlayerHurtLine(void *player, s32 unused_arg, s32 damage_type) {
    TwineUtilActor *actor = player;
    TwineGuardAiData *ai_data = actor->model_or_ai_data;
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(MathUtil_Vec3fAsPosArg(&actor->pos), &cam_idx);
    s32 is_heavy = (damage_type & 0xFF) != 0;
    u16 sfx_id;
    s32 voice;

    (void)unused_arg;
    switch ((TwineCharacterVoiceModel)ai_data->model_id) {
    case TWINE_MODEL_0B:
    case TWINE_MODEL_0C:
    case TWINE_MODEL_0D:
    case TWINE_MODEL_0E:
    case TWINE_MODEL_0F:
    case TWINE_MODEL_10:
    case TWINE_MODEL_11:
    case TWINE_MODEL_12:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_1, 4) : 0x18CU;
        break;
    case TWINE_MODEL_04:
    case TWINE_MODEL_0A:
    case TWINE_MODEL_1E:
    case TWINE_MODEL_1F:
    case TWINE_MODEL_24:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_4, 2) : 0x158U;
        break;
    case TWINE_MODEL_45:
    case TWINE_MODEL_48:
    case TWINE_MODEL_72:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_5, 2) : 0x188U;
        break;
    case TWINE_MODEL_1B:
    case TWINE_MODEL_1C:
    case TWINE_MODEL_1D:
    case TWINE_MODEL_23:
    case TWINE_MODEL_3B:
    case TWINE_MODEL_50:
    case TWINE_MODEL_54:
    case TWINE_MODEL_55:
    case TWINE_MODEL_59:
    case TWINE_MODEL_5E:
    case TWINE_MODEL_6E:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_6, 4)
                                 : MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_12, 2);
        break;
    case TWINE_MODEL_30:
    case TWINE_MODEL_31:
    case TWINE_MODEL_71:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_9, 3) : 0x158U;
        break;
    case TWINE_MODEL_00:
    case TWINE_MODEL_05:
    case TWINE_MODEL_06:
    case TWINE_MODEL_08:
    case TWINE_MODEL_14:
    case TWINE_MODEL_22:
    case TWINE_MODEL_27:
    case TWINE_MODEL_39:
    case TWINE_MODEL_5C:
    case TWINE_MODEL_5D:
    case TWINE_MODEL_61:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_2, 3)
                                 : MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_12, 2);
        break;
    case TWINE_MODEL_13:
    case TWINE_MODEL_2A:
    case TWINE_MODEL_33:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_8, 3) : 0x146U;
        break;
    case TWINE_MODEL_28:
    case TWINE_MODEL_29:
    case TWINE_MODEL_43:
    case TWINE_MODEL_49:
    case TWINE_MODEL_4A:
    case TWINE_MODEL_4E:
    case TWINE_MODEL_53:
    case TWINE_MODEL_5A:
    case TWINE_MODEL_60:
    case TWINE_MODEL_64:
    case TWINE_MODEL_6A:
    case TWINE_MODEL_6B:
    case TWINE_MODEL_70:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_10, 7)
                                 : MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_19, 8);
        break;
    case TWINE_MODEL_16:
    case TWINE_MODEL_17:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_17, 2) : 0x188U;
        break;
    case TWINE_MODEL_19:
    case TWINE_MODEL_1A:
    case TWINE_MODEL_41:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_7, 2) : 0x158U;
        break;
    case TWINE_MODEL_42:
    case TWINE_MODEL_44:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_11, 2)
                                 : MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_12, 2);
        break;
    case TWINE_MODEL_51:
    case TWINE_MODEL_52:
    case TWINE_MODEL_5B:
    case TWINE_MODEL_75:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_13, 4)
                                 : MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_14, 2);
        break;
    case TWINE_MODEL_09:
    case TWINE_MODEL_38:
    case TWINE_MODEL_78:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_18, 3) : 0x18CU;
        break;
    case TWINE_MODEL_15:
    case TWINE_MODEL_2C:
    case TWINE_MODEL_2D:
    case TWINE_MODEL_2E:
    case TWINE_MODEL_2F:
    case TWINE_MODEL_36:
    case TWINE_MODEL_37:
    case TWINE_MODEL_4B:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_15, 7)
                                 : MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_19, 8);
        break;
    case TWINE_MODEL_02:
    case TWINE_MODEL_25:
    case TWINE_MODEL_32:
    case TWINE_MODEL_57:
    case TWINE_MODEL_58:
    case TWINE_MODEL_68:
    case TWINE_MODEL_69:
    case TWINE_MODEL_76:
    case TWINE_MODEL_77:
        sfx_id = (is_heavy != 0) ? MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_16, 2)
                                 : MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_12, 2);
        break;
    default:
        if ((ai_data->ai_flags & 0x200000U) != 0U) {
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_3, 3);
        } else {
            sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayPlayerHurtLine_Block_2, 3);
        }
        break;
    }

    voice = Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF);
    Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], MathUtil_Vec3fAsPosArg(&actor->pos), 0.0f);
}

void Sfx_PlayWeaponReload(u16 *world_pos, s32 reload_type) {
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(world_pos, &cam_idx);
    u16 sfx_id;
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();

    if ((reload_type & 0xFF) != 0) {
        sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayWeaponReload_Block_1, 3);
    } else {
        sfx_id = MathUtil_PickRandomSfx(&gSfx_PlayWeaponReload_Block_2, 3);
    }
    Sfx_UpdateSpatialPanAndVolume(Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF), cameras[(u16)cam_idx], world_pos, 0.0f);
}

void Sfx_PlayWeaponHitStub(void) {
}

void Sfx_PlayDoorMetal(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayDoorMetal_VecBuf, 3);
}

void Sfx_PlaySwitchClick(void) {
    Vec3f origin = {0.0f, 0.0f, 0.0f};
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(MathUtil_Vec3fAsPosArg(&origin), &cam_idx);

    Sfx_PlayWithAttenuation((s32)MathUtil_PickRandomSfx(&gSfx_PlaySwitchClick_Block, 2), dist, 0xFF);
}

void Sfx_PlayDoorWood(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayDoorWood_VecBuf, 2);
}

void Sfx_PlayDoorSlide(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayDoorSlide_VecBuf, 6);
}

void Sfx_PlayElevatorHum(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayElevatorHum_VecBuf, 3);
}

void Sfx_PlayGateHeavy(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayGateHeavy_VecBuf, 3);
}

void Sfx_PlayDoorClose(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayDoorClose_VecBuf, 2);
}

void Sfx_PlayPickupCollect(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayPickupCollect_VecBuf, 0xA);
}

void Sfx_PlayBulletRicochet(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayBulletRicochet_VecBuf, 4);
}

void Sfx_PlayBulletImpact(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayBulletImpact_VecBuf, 3);
}

void Sfx_PlayItemPickupByType(u16 *world_pos, u8 item_category) {
    u32 *sfx_table;
    s32 count;

    switch ((TwinePickupCategory)item_category) {
    case TWINE_PICKUP_CAT_AMMO:
        sfx_table = &gSfx_PlayItemPickupByType_Block_3;
        count = 2;
        break;
    case TWINE_PICKUP_CAT_ARMOR:
    case TWINE_PICKUP_CAT_WEAPON:
    case TWINE_PICKUP_CAT_GADGET:
        sfx_table = &gSfx_PlayItemPickupByType_Block_1;
        count = 1;
        break;
    case TWINE_PICKUP_CAT_KEYCARD:
    case TWINE_PICKUP_CAT_MISC:
        sfx_table = &gSfx_PlayItemPickupByType_Block_4;
        count = 1;
        break;
    case TWINE_PICKUP_CAT_HEALTH:
    default:
        sfx_table = &gSfx_PlayItemPickupByType_Block_2;
        count = 2;
        break;
    }

    MathUtil_PlayRandomSfxAtPos(world_pos, sfx_table, count);
}

void Sfx_PlayWaterSplash(u16 *world_pos, u32 splash_size) {
    if (splash_size < 2U) {
        s16 cam_idx;
        f32 dist = Sfx_GetNearestPlayerDistance(world_pos, &cam_idx);
        u16 *table = MathUtil_GetSfxIdTable(&gSfx_PlayWaterSplash_Block);
        TwineCameraListener **cameras = MathUtil_GetCameraListeners();
        s32 voice = Sfx_PlayWithAttenuation((s32)table[splash_size], dist, 0xFF);

        Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], world_pos, 0.0f);
    }
}

void Sfx_PlayExplosion(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayExplosion_VecBuf, 7);
}

void Sfx_PlayShellCasing(void) {
    Sfx_PlayWithAttenuation((s32)MathUtil_PickRandomSfx(&gSfx_PlayShellCasing_Block, 4), 0.0f, 0xFF);
}

void Sfx_PlayGuardGunshot(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayGuardGunshot_VecBuf, 3);
}

void Sfx_PlayGlassShatter(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayGlassShatter_VecBuf, 5);
}

void Sfx_PlayMeleeImpact(s32 actor_ptr) {
    TwineUtilActor *actor = (OpaquePtr)(uintptr_t)(u32)(actor_ptr);
    u16 *world_pos = MathUtil_Vec3fAsPosArg(&actor->pos);

    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayMeleeImpact_VecBuf, 2);
}

void Sfx_PlayGuardHurtLight(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayGuardHurtLight_VecBuf, 1);
}

void Sfx_PlayGuardHurtHeavy(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayGuardHurtHeavy_VecBuf, 1);
}

void Sfx_PlayGuardDeath(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayGuardDeath_VecBuf, 1);
}

void Sfx_PlayMissionAlarm(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlayMissionAlarm_VecBuf, 4);
}

void Sfx_PlayIdAtWorldPos(u16 *world_pos, u16 sfx_id) {
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(world_pos, &cam_idx);
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();
    s32 voice = Sfx_PlayWithAttenuation((s32)sfx_id, dist, 0xFF);

    Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], world_pos, 0.0f);
}

void Sfx_PlayPropSoundByType(void *entity) {
    TwineUtilActor *actor = entity;
    TwinePropAudioData *prop = actor->model_or_ai_data;
    u16 *world_pos = MathUtil_Vec3fAsPosArg(&actor->pos);

    if ((prop->prop_flags & 8U) != 0U) {
        switch ((TwinePropSoundType)prop->sound_type) {
        case TWINE_PROP_SFX_DOOR_WOOD:
            Sfx_PlayDoorWood(world_pos);
            break;
        case TWINE_PROP_SFX_DOOR_SLIDE:
            Sfx_PlayDoorSlide(world_pos);
            break;
        case TWINE_PROP_SFX_ELEVATOR_A:
        case TWINE_PROP_SFX_ELEVATOR_B:
            Sfx_PlayElevatorHum(world_pos);
            break;
        case TWINE_PROP_SFX_GATE_HEAVY:
            Sfx_PlayGateHeavy(world_pos);
            break;
        case TWINE_PROP_SFX_SWITCH:
            Sfx_PlaySwitchClick();
            break;
        case TWINE_PROP_SFX_DOOR_CLOSE:
            Sfx_PlayDoorClose(world_pos);
            break;
        case TWINE_PROP_SFX_DOOR_METAL:
        case TWINE_PROP_SFX_DOOR_METAL_B:
        default:
            Sfx_PlayDoorMetal(world_pos);
            break;
        }
    }
}

void Sfx_PlayActorActionSound(void *entity, u16 sfx_id) {
    TwineUtilActor *actor = entity;
    TwinePropAudioData *prop = actor->model_or_ai_data;
    u16 *world_pos = MathUtil_U16ToPosPtr(sfx_id);
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();
    s16 cam_idx;
    f32 dist = Sfx_GetNearestPlayerDistance(world_pos, &cam_idx);
    s32 sound_to_play;
    s32 voice;

    switch ((TwineActorActionSoundId)prop->sound_type) {
    case TWINE_ACTOR_ACT_1:
    case TWINE_ACTOR_ACT_9:
        sound_to_play = 0x43;
        break;
    case TWINE_ACTOR_ACT_2:
        sound_to_play = 0x244;
        break;
    case TWINE_ACTOR_ACT_3:
        sound_to_play = 0x247;
        break;
    case TWINE_ACTOR_ACT_4:
    case TWINE_ACTOR_ACT_8:
        sound_to_play = 0x246;
        break;
    case TWINE_ACTOR_ACT_5:
        sound_to_play = 0x238;
        break;
    case TWINE_ACTOR_ACT_6:
        sound_to_play = 0x248;
        break;
    case TWINE_ACTOR_ACT_7:
        sound_to_play = 0x245;
        break;
    default:
        sound_to_play = 0x44;
        break;
    }

    voice = Sfx_PlayWithAttenuation(sound_to_play, dist, 0xFF);
    Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], world_pos, 0.0f);
}

void Sfx_PlaySurfaceConcrete(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlaySurfaceConcrete_VecBuf, 6);
}

void Sfx_PlaySurfaceMetal(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlaySurfaceMetal_VecBuf, 6);
}

void Sfx_PlaySurfaceWood(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlaySurfaceWood_VecBuf, 6);
}

void Sfx_PlaySurfaceSnow(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlaySurfaceSnow_VecBuf, 6);
}

void Sfx_PlaySurfaceStone(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlaySurfaceStone_VecBuf, 6);
}

void Sfx_PlaySurfaceCarpet(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlaySurfaceCarpet_VecBuf, 3);
}

void Sfx_PlaySurfaceVent(u16 *world_pos) {
    MathUtil_PlayRandomSfxAtPos(world_pos, &gSfx_PlaySurfaceVent_VecBuf, 5);
}

void Sfx_PlaySurfaceDefaultStub(void) {
}

void Sfx_PlaySurfaceImpactByMaterial(u16 *world_pos, s32 material_id) {
    switch ((TwineSurfaceMaterialId)material_id) {
    case TWINE_SURFACE_METAL:
        Sfx_PlaySurfaceMetal(world_pos);
        break;
    case TWINE_SURFACE_WOOD:
        Sfx_PlaySurfaceWood(world_pos);
        break;
    case TWINE_SURFACE_SNOW:
    case TWINE_SURFACE_SNOW_ALT:
        Sfx_PlaySurfaceSnow(world_pos);
        break;
    case TWINE_SURFACE_STONE:
        Sfx_PlaySurfaceStone(world_pos);
        break;
    case TWINE_SURFACE_CARPET:
        Sfx_PlaySurfaceCarpet(world_pos);
        break;
    case TWINE_SURFACE_DEFAULT:
        Sfx_PlaySurfaceDefaultStub();
        break;
    case TWINE_SURFACE_CONCRETE:
    case TWINE_SURFACE_CONCRETE_ALT:
    default:
        Sfx_PlaySurfaceConcrete(world_pos);
        break;
    }
}

void Sfx_StopLoopingChannel(void *loop_state) {
    TwineLoopSoundState *state = loop_state;

    if (state->voice_handle != -1) {
        state->active_state = TWINE_LOOP_SFX_IDLE;
        Sfx_StopVoiceAndUnregister(state->voice_handle);
        state->voice_handle = -1;
    }
}

void Sfx_UpdateLooping3DSound(void *entity, void *loop_state) {
    TwineUtilActor *actor = entity;
    TwineLoopSoundState *state = loop_state;
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();
    u16 *world_pos = MathUtil_Vec3fAsPosArg(&actor->pos);
    s16 cam_idx;

    if ((state == NULL) || (state->sfx_id == 0U)) {
        return;
    }

    if (actor->type_id == TWINE_UTIL_ACTOR_RADAR_F) {
        f32 dist = Sfx_GetNearestPlayerDistance(world_pos, &cam_idx) - state->inner_radius;

        if ((cameras[(u16)cam_idx]->flags & 8U) != 0U) {
            if (state->require_indoors_flag == 1U) {
                dist = 65536.0f;
            }
        } else if (state->require_indoors_flag == 0U) {
            dist = 65536.0f;
        }

        switch ((TwineLoopSoundStateCode)state->active_state) {
        case TWINE_LOOP_SFX_IDLE:
            if (dist < state->inner_radius) {
                s32 voice = Sfx_PlayWithAttenuation((s32)state->sfx_id, 0.0f, (s32)state->max_volume);

                state->voice_handle = voice;
                Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], world_pos, 0.0f);
                Actor_NotifyRadius(actor->room_head, 2, 0x20000, world_pos, 0.0f, 1);
                state->active_state = TWINE_LOOP_SFX_PLAYING;
            }
            break;
        case TWINE_LOOP_SFX_PLAYING:
            if (state->outer_radius < dist) {
                state->voice_handle = -1;
                state->active_state = TWINE_LOOP_SFX_IDLE;
            }
            break;
        }
    } else {
        u8 *mission_flags = MathUtil_GetMissionFlags();
        f32 inner_r;
        f32 raw_dist;
        f32 clamped_dist;
        f32 span;
        f32 norm_dist;
        f32 vol_f;

        if ((state->stop_flag_idx != 0U) && (mission_flags[state->stop_flag_idx] == state->stop_flag_val)) {
            Sfx_StopVoiceAndUnregister(state->voice_handle);
            state->voice_handle = -1;
            return;
        }

        inner_r = state->inner_radius;
        raw_dist = Sfx_GetNearestPlayerDistance(world_pos, &cam_idx);
        if ((cameras[(u16)cam_idx]->flags & 8U) != 0U) {
            if (state->require_indoors_flag == 1U) {
                raw_dist = 65536.0f;
            }
        } else if (state->require_indoors_flag == 0U) {
            raw_dist = 65536.0f;
        }

        clamped_dist = raw_dist - inner_r;
        if (clamped_dist < 0.0f) {
            clamped_dist = 0.0f;
        }
        span = state->outer_radius - inner_r;
        if (span < clamped_dist) {
            clamped_dist = span;
        }
        norm_dist = clamped_dist / span;
        vol_f = 127.0f - (norm_dist * norm_dist * 127.0f);
        state->current_volume = vol_f;

        switch ((TwineLoopSoundStateCode)state->active_state) {
        case TWINE_LOOP_SFX_IDLE:
            if (vol_f > 0.0f) {
                s32 voice = Sfx_PlayWithVolume((s32)state->sfx_id, (s32)vol_f, (s32)state->max_volume);

                state->voice_handle = voice;
                Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], world_pos, state->prev_distance - raw_dist);
                state->prev_distance = raw_dist;
                if (state->voice_handle != -1) {
                    state->active_state = TWINE_LOOP_SFX_PLAYING;
                }
                if (actor->type_id == TWINE_UTIL_ACTOR_RADAR_57) {
                    actor->flags |= 1U;
                }
            }
            break;
        case TWINE_LOOP_SFX_PLAYING:
            {
                s32 voice = Sfx_SetVoiceVolume(state->voice_handle, (s32)vol_f);

                state->voice_handle = voice;
                if (voice == -1) {
                    state->active_state = TWINE_LOOP_SFX_IDLE;
                    return;
                }
                Sfx_UpdateSpatialPanAndVolume(voice, cameras[(u16)cam_idx], world_pos, state->prev_distance - raw_dist);
                state->prev_distance = raw_dist;
            }
            break;
        }
    }
}

void Sfx_UpdateEntityLoop(void *entity) {
    TwineUtilActor *actor = entity;

    Sfx_UpdateLooping3DSound(actor, actor->ext_data);
    actor->flags &= 1U;
}

void Sfx_StopAllEmitterLoops(void) {
    TwineUtilActor *cur = MathUtil_GetActorListHead();

    while (cur != NULL) {
        if ((u32)(cur->type_id - TWINE_UTIL_ACTOR_RADAR_E) < 2U) {
            Sfx_StopLoopingChannel(cur->ext_data);
        }
        cur = cur->global_next;
    }
}
