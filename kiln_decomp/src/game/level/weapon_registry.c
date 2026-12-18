/* Modular unit level/weapon_registry: WeaponRegistry_FindById, WeaponRegistry_UnloadUnusedModels, WeaponRegistry_ClampAndValidateIndex and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

static WeaponRegistryEntry *StageActors_FindWeaponEntryById(s32 weapon_id);
static void StageActors_SetWeaponUnlockBits(const u8 *weapon_ids, s32 count, u16 bit_val);

static WeaponRegistryEntry *StageActors_FindWeaponEntryById(s32 weapon_id) {
    WeaponRegistryEntry *cur = StageActors_GetWeaponRegistry();

    if (cur->name_text_id != 0U) {
        while ((s32)cur->weapon_id != weapon_id) {
            cur++;
            if (cur->name_text_id == 0U) {
                break;
            }
        }
    }
    StageActors_SetActiveWeaponEntry(cur);
    return (cur->name_text_id != 0U) ? cur : NULL;
}

s32 WeaponRegistry_FindById(s32 weapon_id) {
    return (s32)(uintptr_t)(StageActors_FindWeaponEntryById(weapon_id));
}

void WeaponRegistry_UnloadUnusedModels(void) {
    WeaponRegistryEntry *cur = StageActors_GetWeaponRegistry();
    WeaponModelBankEntry *bank_entries = StageActors_GetWeaponModelBankEntries();

    StageActors_SetActiveWeaponEntry(cur);
    if (cur->name_text_id != 0U) {
        do {
            if ((cur->flags & 1U) != 0U) {
                ModelAsset_UnloadBank((s32)bank_entries[cur->weapon_id].bank_id_ptr[0]);
            }
            cur++;
            StageActors_SetActiveWeaponEntry(cur);
        } while (cur->name_text_id != 0U);
    }
}

s32 WeaponRegistry_ClampAndValidateIndex(s32 weapon_slot, s32 allow_unarmed) {
    s32 slot = weapon_slot;

    if (slot > 0x77) {
        slot = (allow_unarmed < 1) ? 0x76 : 0;
    }
    if (slot < 0) {
        slot = 0x76;
    }
    if (allow_unarmed < 0) {
        while ((WeaponRegistry_IsSlotUnlocked(slot) & 0xFFFF) == 0) {
            slot--;
            if (slot <= 0) {
                slot = 0x77;
            }
        }
    } else {
        while ((WeaponRegistry_IsSlotUnlocked(slot) & 0xFFFF) == 0) {
            slot++;
            if (slot >= 0x77) {
                slot = 0;
            }
        }
    }
    return slot;
}

u32 WeaponRegistry_GetIdBySlot(s32 weapon_slot) {
    WeaponRegistryEntry *entries = StageActors_GetWeaponRegistry();
    s32 slot = (weapon_slot < 0x7A) ? weapon_slot : 0;

    if (slot < 0) {
        slot = 0x78;
    }
    return (u32)entries[slot].weapon_id;
}

s32 WeaponRegistry_GetSlotById(s32 weapon_id) {
    WeaponRegistryEntry *cur = StageActors_GetWeaponRegistry();
    s32 idx = 0;

    if (cur->name_text_id != 0U) {
        while ((s32)cur->weapon_id != weapon_id) {
            cur++;
            idx++;
            if (cur->name_text_id == 0U) {
                break;
            }
        }
    }
    StageActors_SetActiveWeaponEntry(cur);
    return idx;
}

s32 WeaponRegistry_IsSlotUnlocked(s32 weapon_slot) {
    WeaponRegistryEntry *entries = StageActors_GetWeaponRegistry();

    return (s32)(entries[weapon_slot].flags & 1U);
}

void WeaponRegistry_GetNameText(s32 weapon_slot) {
    WeaponRegistryEntry *entries = StageActors_GetWeaponRegistry();

    (void)Text_GetStringPtr((s32)entries[weapon_slot].name_text_id, NULL);
}

s32 WeaponRegistry_GetPrimaryDamage(void) {
    WeaponRegistryEntry *entry = StageActors_GetActiveWeaponEntry();

    if (entry == NULL) {
        return 0x64;
    }
    return (s32)entry->primary_damage;
}

s32 WeaponRegistry_GetRangeOrSpeed(void) {
    WeaponRegistryEntry *entry = StageActors_GetActiveWeaponEntry();

    if (entry == NULL) {
        return 0x64;
    }
    return (s32)(((u32)entry->range_or_speed * 0x0AU) & 0xFFU);
}

s32 WeaponRegistry_GetSecondaryStat(void) {
    WeaponRegistryEntry *entry = StageActors_GetActiveWeaponEntry();

    if (entry == NULL) {
        return 0x64;
    }
    return (s32)(entry->flags & 0xFFU);
}

s32 WeaponRegistry_HasFlagBit7(s32 weapon_slot) {
    WeaponRegistryEntry *entries = StageActors_GetWeaponRegistry();

    return (s32)((entries[weapon_slot].flags >> 7) & 1U);
}

void WeaponRegistry_TouchActiveSlot(void) {
    if (StageActors_GetActiveWeaponEntry() == NULL) {
        StageActors_SetActiveWeaponEntry(StageActors_GetWeaponRegistry());
    }
}

static void StageActors_SetWeaponUnlockBits(const u8 *weapon_ids, s32 count, u16 bit_val) {
    WeaponRegistryEntry *entries = StageActors_GetWeaponRegistry();
    s32 i;
    s32 slot;

    for (i = 0; i < count; i++) {
        slot = WeaponRegistry_GetSlotById((s32)weapon_ids[i]);
        entries[slot].flags = (u16)((entries[slot].flags & 0xFFFEU) | bit_val);
    }
}

void WeaponRegistry_DispatchWeaponAction(s32 action_id, s32 param) {
    static const u8 kCat1Ids[6] = { 0x30, 0x27, 0x0D, 0x2C, 0x60, 0x10 };
    static const u8 kCat2Ids[5] = { 0x59, 0x72, 0x5D, 0x5C, 0x5E };
    static const u8 kCat3Ids[6] = { 0x5A, 0x6B, 0x6A, 0x70, 0x0C, 0x0E };
    static const u8 kCat4Ids[5] = { 0x12, 0x38, 0x5B, 0x09, 0x4B };
    static const u8 kCat5Ids[16] = {
        0x19, 0x04, 0x05, 0x1E, 0x22, 0x20, 0x21, 0x1F,
        0x2D, 0x08, 0x07, 0x42, 0x57, 0x15, 0x76, 0x77
    };
    static const u8 kCat6Ids[11] = {
        0x24, 0x25, 0x17, 0x0A, 0x32, 0x1B, 0x14, 0x1D, 0x1C, 0x23, 0x0B
    };
    static const u8 kCat7Ids[8] = { 0x0F, 0x51, 0x4A, 0x53, 0x68, 0x69, 0x49, 0x64 };
    static const u8 kCat8Ids[9] = { 0x2E, 0x2F, 0x3B, 0x3A, 0x44, 0x06, 0x61, 0x36, 0x37 };
    static const u8 kCat9Ids[6] = { 0x02, 0x29, 0x28, 0x58, 0x43, 0x4E };
    static const u8 kCat10Ids[5] = { 0x18, 0x6E, 0x71, 0x75, 0x41 };

    u16 bit_val = (u16)(param & 1);
    u8 *unlock_flags = StageActors_GetWeaponUnlockFlags();

    switch ((WeaponUnlockCategory)(action_id & 0xFF)) {
    case WEAPON_UNLOCK_CAT_NONE:
        return;
    case WEAPON_UNLOCK_CAT_PISTOLS:
        StageActors_SetWeaponUnlockBits(kCat1Ids, ARRAY_COUNT(kCat1Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_SMGS:
        StageActors_SetWeaponUnlockBits(kCat2Ids, ARRAY_COUNT(kCat2Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_RIFLES:
        StageActors_SetWeaponUnlockBits(kCat3Ids, ARRAY_COUNT(kCat3Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_HEAVY:
        StageActors_SetWeaponUnlockBits(kCat4Ids, ARRAY_COUNT(kCat4Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_SPECIAL_A:
        StageActors_SetWeaponUnlockBits(kCat5Ids, ARRAY_COUNT(kCat5Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_SPECIAL_B:
        StageActors_SetWeaponUnlockBits(kCat6Ids, ARRAY_COUNT(kCat6Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_GADGETS:
        StageActors_SetWeaponUnlockBits(kCat7Ids, ARRAY_COUNT(kCat7Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_EXPLOSIVES:
        StageActors_SetWeaponUnlockBits(kCat8Ids, ARRAY_COUNT(kCat8Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_EXTRA:
        StageActors_SetWeaponUnlockBits(kCat9Ids, ARRAY_COUNT(kCat9Ids), bit_val);
        break;
    case WEAPON_UNLOCK_CAT_MP_PACK:
        StageActors_SetWeaponUnlockBits(kCat10Ids, ARRAY_COUNT(kCat10Ids), bit_val);
        break;
    default:
        break;
    }
    unlock_flags[action_id & 0xFF] = (u8)param;
}
