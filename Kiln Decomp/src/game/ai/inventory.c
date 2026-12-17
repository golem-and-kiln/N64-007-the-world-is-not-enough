/* Modular unit ai/inventory: Inventory_AddWeapon, Inventory_SetItemFlag, Inventory_HasItem and helpers. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

s32 Inventory_AddWeapon(s32 player_state, s32 weapon_id, s32 ammo_flags) {
    AiPlayerData *player_data = Ai_AsPlayerData((OpaquePtr)(uintptr_t)(u32)(player_state));
    u32 wpn_byte;
    s16 idx;

    if (player_data == NULL) {
        return 0;
    }
    wpn_byte = (u32)weapon_id & 0xFFU;
    if (wpn_byte == 0x17U || wpn_byte == 0x18U || wpn_byte == 0x19U) {
        return 0;
    }
    for (idx = 1; idx < 0x1E; idx++) {
        if ((u32)((player_data->item_entries[idx] >> 8U) & 0xFFU) == wpn_byte) {
            return 1;
        }
    }
    {
        s16 slot_weapon = Ai_GetWeaponSlotTable()[wpn_byte].weapon_id;
        if (slot_weapon != -1) {
            Ai_GetWeaponSlot(player_data, slot_weapon)->unlocked = 1U;
        }
    }
    if (wpn_byte < 0x1FU) {
        player_data->item_entries[wpn_byte] = (u16)(wpn_byte | (((u32)ammo_flags & 0xFFU) << 8U));
        return 1;
    }
    return 0;
}

s32 Inventory_SetItemFlag(s32 player_state, s32 item_id, s32 flag_value) {
    AiPlayerData *player_data = Ai_AsPlayerData((OpaquePtr)(uintptr_t)(u32)(player_state));
    u32 idx;

    for (idx = 1U; idx < 0x1EU; idx++) {
        u16 entry = player_data->item_entries[idx];
        u32 entry_lo = entry & 0xFFU;
        if (entry_lo == ((u32)item_id & 0xFFU) && (entry >> 8U) == ((u32)flag_value & 0xFFU)) {
            s16 slot_weapon;
            player_data->item_entries[idx] = 0x100U;
            slot_weapon = Ai_GetWeaponSlotTable()[entry_lo].weapon_id;
            if (slot_weapon != -1) {
                Ai_GetWeaponSlot(player_data, slot_weapon)->unlocked = 0U;
            }
            return 1;
        }
    }
    return 0;
}

s32 Inventory_HasItem(s32 player_state, s32 item_id, s32 unused_arg) {
    AiPlayerData *player_data = Ai_AsPlayerData((OpaquePtr)(uintptr_t)(u32)(player_state));
    u32 idx;

    for (idx = 1U; idx < 0x1EU; idx++) {
        u16 entry = player_data->item_entries[idx];
        if ((entry & 0xFFU) == ((u32)item_id & 0xFFU) && (entry >> 8U) == ((u32)unused_arg & 0xFFU)) {
            return 1;
        }
    }
    return 0;
}

void Inventory_ClearItems(void *player_state) {
    AiPlayerData *player_data = Ai_AsPlayerData(player_state);

    if (player_data != NULL) {
        Ai_Memset(player_data->item_entries, 0, 0x3CU);
        player_data->equipped_slot_index = 0U;
    }
}

u32 Inventory_GetItemState(s32 player_state, s32 item_id) {
    AiPlayerData *player_data = Ai_AsPlayerData((OpaquePtr)(uintptr_t)(u32)(player_state));
    u32 slot = (u32)item_id & 0xFFU;

    if (player_data != NULL && slot < 0x1EU) {
        return (u32)((player_data->item_entries[slot] >> 8U) & 0xFFU);
    }
    return 0U;
}
