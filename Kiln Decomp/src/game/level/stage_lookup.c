/* Modular unit level/stage_lookup: StageLookup_RemapMenuItemId, StageLookup_RemapLevelId, StageLookup_FindEntry and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

s32 StageLookup_RemapMenuItemId(s32 menu_item_id) {
    static const u8 kMenuItemRemap[28] = {
        0x02, 0x14, 0x10, 0x22, 0x19, 0x26, 0x01, 0x0B,
        0x29, 0x28, 0x1C, 0x12, 0x1D, 0x21, 0x18, 0x1F,
        0x07, 0x0C, 0x27, 0x09, 0x1A, 0x20, 0x00, 0x15,
        0x16, 0x13, 0x17, 0x04
    };

    if ((u32)menu_item_id >= 28U) {
        return 2;
    }
    return (s32)kMenuItemRemap[menu_item_id];
}

s32 StageLookup_RemapLevelId(s32 level_id) {
    static const u8 kLevelIdRemap[42] = {
        0x16, 0x06, 0x00, 0x00, 0x1B, 0x00, 0x00, 0x10,
        0x00, 0x13, 0x00, 0x07, 0x11, 0x00, 0x00, 0x00,
        0x02, 0x00, 0x0B, 0x19, 0x01, 0x17, 0x18, 0x1A,
        0x0E, 0x04, 0x14, 0x00, 0x0A, 0x0C, 0x00, 0x0F,
        0x15, 0x0D, 0x03, 0x00, 0x00, 0x00, 0x05, 0x12,
        0x09, 0x08
    };

    if ((u32)level_id >= 42U) {
        return 0;
    }
    return (s32)kLevelIdRemap[level_id];
}

void *StageLookup_FindEntry(void *lookup_root, s32 entry_id) {
    StageLookupTableHeader *header = (StageLookupTableHeader *)lookup_root;
    StageLookupEntry *cursor = header->entries;
    s32 i = 0;

    if (header->entry_count != 0) {
        while (cursor->entry_id != entry_id) {
            i++;
            cursor++;
            if (i >= (s32)header->entry_count) {
                return NULL;
            }
        }
        return cursor;
    }
    return NULL;
}

void *StageLookup_FindEntryByIndex(void *lookup_root, s32 entry_id, s32 target_slot) {
    StageLookupTableHeader *header = (StageLookupTableHeader *)lookup_root;
    StageLookupEntry *cursor = header->entries;
    s32 found_count = 0;
    s32 i = 0;

    if (header->entry_count != 0) {
        do {
            if (cursor->entry_id == entry_id) {
                if (found_count == target_slot) {
                    return cursor;
                }
                found_count++;
            }
            i++;
            cursor++;
        } while (i < (s32)header->entry_count);
    }
    return NULL;
}

void *TwineStageLookup_FindPayload(void *lookup_root, u16 entry_id) {
    StageLookupEntry *entry = (StageLookupEntry *)StageLookup_FindEntry(lookup_root, (s32)entry_id);

    if (entry == NULL) {
        return NULL;
    }
    return entry + 1;
}

s32 StageLookup_HasEntry(void *lookup_root, s32 entry_id) {
    StageLookupTableHeader *header = (StageLookupTableHeader *)lookup_root;
    StageLookupEntry *cursor = header->entries;
    s32 i = 0;

    if (header->entry_count != 0) {
        while (cursor->entry_id != entry_id) {
            i++;
            cursor++;
            if (i >= (s32)header->entry_count) {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}
