/* Modular unit input/controller_pak: Pak_AsciiToN64Code, Pak_N64CodeToAscii, Pak_ExecuteCommandSync and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Pak_AsciiToN64Code(u8 *dst, s8 *src, s32 mode) {
    u32 len = (u32)mode & 0xFFU;
    u32 idx;

    memset(dst, 0, len);
    if (len != 0U) {
        s8 *scan = src;
        s8 *end = src + len;

        while (scan < end) {
            if (len == 4U && *scan == 0) {
                break;
            }
            if ((u8)*scan >= 0x42U) {
                sprintf(Input_U8PtrToCharPtr(dst), "%s", Input_VoidPtrToCharPtr(Text_GetStringPtr(0x3003, NULL)));
                return;
            }
            scan++;
        }
    }
    for (idx = 0; idx < len; idx++) {
        s8 ch = src[idx];

        if (ch == 0) {
            dst[idx] = 0x20U;
        } else if ((u32)(u8)ch < 0x42U) {
            dst[idx] = (u8)kStr_0123456789ABCDEFGHIJKLMN_2750[(u16)ch];
        }
    }
}

void Pak_N64CodeToAscii(s8 *dst, s8 *src, s32 len) {
    u32 count = (u32)len & 0xFFU;
    u32 idx;

    memset(dst, 0, count);
    while (count != 0U && src[count - 1U] == 0x20) {
        count--;
    }
    for (idx = 0; idx < count; idx++) {
        s8 target = src[idx];
        u32 table_idx = 0;
        u32 matched = 0;

        while (table_idx < 0x42U) {
            if (kStr_0123456789ABCDEFGHIJKLMN_2750[table_idx] == target) {
                matched = 1;
                break;
            }
            table_idx++;
        }
        dst[idx] = (s8)(matched != 0U ? table_idx : 0U);
    }
}

s32 Pak_ExecuteCommandSync(void) {
    gPak_ExecuteCommandSync_Counter = 0;
    while (gInput_PollSiAndPak_Flag_2 != 0U) {
        Input_PollSiAndPak();
        gPak_ExecuteCommandSync_Counter++;
        if (gPak_ExecuteCommandSync_Counter >= 0x2710U) {
            break;
        }
    }
    return Input_ReadPakAsyncStatus();
}

s32 Pak_ClearFileTable(void) {
    InputPakSlotInfo *slots = Input_GetPakSlots();
    InputPfsFileState *states = Input_GetPfsFileStates();
    const char *ascii_name = Input_GetPakAsciiNameBuf();
    s16 slot_idx;

    gPak_ClearFileTable_State_1 = -1;
    for (slot_idx = 0; slot_idx < 0x10; slot_idx++) {
        if (slots[slot_idx].occupied != 0U
            && states[slot_idx].game_code == 0x4E4F3745U
            && states[slot_idx].company_code == 0x3639U
            && strcmp(slots[slot_idx].game_name, ascii_name) != 0) {
            gPak_ClearFileTable_State_1 = slot_idx;
            break;
        }
    }
    if (gPak_ClearFileTable_State_1 == -1) {
        if (gPak_ClearFileTable_Block_2 >= gPak_ClearFileTable_Block_1 || gPak_GetFreeBlocks_Block < gPak_ClearFileTable_State_2) {
            return 1;
        }
    }
    return 0;
}

s32 Pak_MapPfsError(s32 pfs_error) {
    u16 status_code;

    gPak_FormatCard_State = -1;
    switch ((InputPfsErrorCode)pfs_error) {
    case INPUT_PFS_ERR_OK:
        status_code = INPUT_PAK_STATUS_OK;
        break;
    case INPUT_PFS_ERR_NOPACK:
        status_code = INPUT_PAK_STATUS_NOPACK;
        break;
    case INPUT_PFS_ERR_NEW_PACK:
        status_code = INPUT_PAK_STATUS_NEW_PACK;
        break;
    case INPUT_PFS_ERR_INCONSISTENT:
    case INPUT_PFS_ERR_BAD_DATA:
    case INPUT_PFS_ERR_ID_FATAL:
        status_code = INPUT_PAK_STATUS_ID_FATAL;
        gPak_FormatCard_State = gPak_InitPort_State;
        break;
    case INPUT_PFS_ERR_CONTRFAIL:
        status_code = INPUT_PAK_STATUS_CONTRFAIL;
        break;
    case INPUT_PFS_ERR_DATA_FULL:
    case INPUT_PFS_ERR_DIR_FULL:
        status_code = INPUT_PAK_STATUS_FULL;
        break;
    case INPUT_PFS_ERR_DEVICE:
        status_code = INPUT_PAK_STATUS_RUMBLE_OR_DEVICE;
        gPak_FormatCard_State = gPak_InitPort_State;
        break;
    default:
        status_code = INPUT_PAK_STATUS_INVALID;
        break;
    }
    gPak_MapPfsError_State = status_code;
    return (s32)gPak_MapPfsError_State;
}

u32 Pak_InitPort(void) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    u8 *active_id = Input_GetActivePakId();
    u16 *active_flags = Input_GetContActiveFlags();
    s32 async_status;

    Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_INIT_PAK, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
    Pak_ExecuteCommandSync();
    if (gPak_InitPort_State != 0) {
        return 0U;
    }
    async_status = Input_ReadPakAsyncStatus();
    if (gPak_MapPfsError_State == INPUT_PAK_STATUS_ID_FATAL) {
        if (async_status == INPUT_PFS_ERR_DEVICE || async_status == INPUT_PFS_ERR_NEW_PACK || async_status == INPUT_PFS_ERR_OK) {
            Pak_QueueAsyncRequest(INPUT_PAK_CMD_MOTOR_INIT, &handles[0], 0, NULL, NULL, 0, NULL, NULL);
            if (Pak_ExecuteCommandSync() == 0) {
                gPak_MapPfsError_State = INPUT_PAK_STATUS_NOPACK;
                active_flags[gPak_InitPort_State] = 1;
                return INPUT_PAK_STATUS_NOPACK;
            }
            Pak_QueueAsyncRequest(INPUT_PAK_CMD_GBPAK_INIT, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
            if (Pak_ExecuteCommandSync() == 0) {
                gPak_MapPfsError_State = INPUT_PAK_STATUS_CORRUPT_ID;
                return INPUT_PAK_STATUS_CORRUPT_ID;
            }
            memcpy(active_id, handles[gPak_InitPort_State].id, 0x20);
            Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_INIT_PAK, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
            if (Pak_ExecuteCommandSync() == 0) {
                gPak_InitPort_Buffer[0] = 0;
                memcpy(active_id, handles[gPak_InitPort_State].id, 0x20);
            }
            gPak_MapPfsError_State = INPUT_PAK_STATUS_NEW_PACK;
            return INPUT_PAK_STATUS_NEW_PACK;
        }
    } else if (gPak_MapPfsError_State == INPUT_PAK_STATUS_REPAIR_FAIL
        || gPak_MapPfsError_State == INPUT_PAK_STATUS_DEVICE_ALT
        || gPak_MapPfsError_State == INPUT_PAK_STATUS_RUMBLE_OR_DEVICE) {
        if (async_status == INPUT_PFS_ERR_ID_FATAL || async_status == INPUT_PFS_ERR_NEW_PACK || async_status == INPUT_PFS_ERR_OK) {
            Pak_QueueAsyncRequest(INPUT_PAK_CMD_MOTOR_INIT, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
            if (Pak_ExecuteCommandSync() == 0) {
                gPak_MapPfsError_State = INPUT_PAK_STATUS_NOPACK;
                active_flags[gPak_InitPort_State] = 1;
                return INPUT_PAK_STATUS_NOPACK;
            }
            Pak_QueueAsyncRequest(INPUT_PAK_CMD_GBPAK_INIT, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
            if (Pak_ExecuteCommandSync() == 0) {
                gPak_MapPfsError_State = INPUT_PAK_STATUS_CORRUPT_ID;
                return INPUT_PAK_STATUS_CORRUPT_ID;
            }
            memcpy(active_id, handles[gPak_InitPort_State].id, 0x20);
            Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_INIT_PAK, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
            if (Pak_ExecuteCommandSync() == 0) {
                gPak_InitPort_Buffer[0] = 0;
                memcpy(active_id, handles[gPak_InitPort_State].id, 0x20);
            }
            gPak_MapPfsError_State = INPUT_PAK_STATUS_NEW_PACK;
            return INPUT_PAK_STATUS_NEW_PACK;
        }
    } else if ((gPak_MapPfsError_State == INPUT_PAK_STATUS_LOAD_OK
        || gPak_MapPfsError_State == INPUT_PAK_STATUS_SAVE_OK
        || gPak_MapPfsError_State == INPUT_PAK_STATUS_DELETE_OK)
        && (async_status == INPUT_PFS_ERR_DEVICE || async_status == INPUT_PFS_ERR_NEW_PACK)) {
        if (async_status == INPUT_PFS_ERR_DEVICE) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_RUMBLE_OR_DEVICE;
            return INPUT_PAK_STATUS_RUMBLE_OR_DEVICE;
        }
        Pak_QueueAsyncRequest(INPUT_PAK_CMD_GBPAK_INIT, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
        if (Pak_ExecuteCommandSync() == 0) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_CORRUPT_ID;
            return INPUT_PAK_STATUS_CORRUPT_ID;
        }
        Pak_QueueAsyncRequest(INPUT_PAK_CMD_MOTOR_INIT, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
        if (Pak_ExecuteCommandSync() == 0) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_NOPACK;
            active_flags[gPak_InitPort_State] = 1;
            return INPUT_PAK_STATUS_NOPACK;
        }
        Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_INIT_PAK, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
        Pak_ExecuteCommandSync();
        async_status = Input_ReadPakAsyncStatus();
        if (async_status == INPUT_PFS_ERR_OK || async_status == INPUT_PFS_ERR_DEVICE || async_status == INPUT_PFS_ERR_ID_FATAL) {
            gPak_InitPort_Buffer[0] = 0;
            memcpy(active_id, handles[gPak_InitPort_State].id, 0x20);
            gPak_MapPfsError_State = INPUT_PAK_STATUS_NEW_PACK;
            return INPUT_PAK_STATUS_NEW_PACK;
        }
        return (u32)Pak_MapPfsError(async_status) & 0xFFFFU;
    }

    if (async_status == 0) {
        u32 idx;

        if (gPak_MapPfsError_State == INPUT_PAK_STATUS_NOPACK
            || gPak_MapPfsError_State == INPUT_PAK_STATUS_CORRUPT_ID
            || gPak_MapPfsError_State == INPUT_PAK_STATUS_ERR_0F) {
            gPak_InitPort_Buffer[0] = 0;
            memcpy(active_id, handles[gPak_InitPort_State].id, 0x20);
            gPak_MapPfsError_State = INPUT_PAK_STATUS_OK;
            return INPUT_PAK_STATUS_OK;
        }
        for (idx = 0; idx < 0x20U; idx++) {
            if (active_id[idx] != handles[gPak_InitPort_State].id[idx]) {
                memcpy(active_id, handles[gPak_InitPort_State].id, 0x20);
                if (gPak_InitPort_Buffer[0] != 0) {
                    gPak_InitPort_Buffer[0] = 0;
                    gPak_MapPfsError_State = INPUT_PAK_STATUS_OK;
                } else {
                    gPak_MapPfsError_State = INPUT_PAK_STATUS_NEW_PACK;
                }
                return gPak_MapPfsError_State;
            }
        }
    }
    if (async_status == INPUT_PFS_ERR_NEW_PACK) {
        Pak_QueueAsyncRequest(INPUT_PAK_CMD_GBPAK_INIT, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
        if (Pak_ExecuteCommandSync() == 0) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_CORRUPT_ID;
            return INPUT_PAK_STATUS_CORRUPT_ID;
        }
        Pak_QueueAsyncRequest(INPUT_PAK_CMD_MOTOR_INIT, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
        if (Pak_ExecuteCommandSync() == 0) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_NOPACK;
            active_flags[gPak_InitPort_State] = 1;
            return INPUT_PAK_STATUS_NOPACK;
        }
        Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_INIT_PAK, &handles[gPak_InitPort_State], gPak_InitPort_State, NULL, NULL, 0, NULL, NULL);
        Pak_ExecuteCommandSync();
        async_status = Input_ReadPakAsyncStatus();
        if (async_status == INPUT_PFS_ERR_OK || async_status == INPUT_PFS_ERR_DEVICE || async_status == INPUT_PFS_ERR_ID_FATAL) {
            gPak_InitPort_Buffer[0] = 0;
            memcpy(active_id, handles[gPak_InitPort_State].id, 0x20);
            gPak_MapPfsError_State = INPUT_PAK_STATUS_NEW_PACK;
            return INPUT_PAK_STATUS_NEW_PACK;
        }
    }
    return (u32)Pak_MapPfsError(async_status) & 0xFFFFU;
}

u32 Pak_FormatAndRepairPort(void) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    u8 *active_id = Input_GetActivePakId();
    u16 *active_flags = Input_GetContActiveFlags();
    u32 init_status = Pak_InitPort() & 0xFFFFU;

    switch ((InputPakStatusCode)init_status) {
    case INPUT_PAK_STATUS_OK:
    case INPUT_PAK_STATUS_RUMBLE_OR_DEVICE:
        Pak_QueueAsyncRequest(
            INPUT_PAK_CMD_PFS_NUM_FILES,
            &handles[gPak_InitPort_State],
            (s32)(uintptr_t)(&gPak_ClearFileTable_Block_1),
            &gPak_ClearFileTable_Block_2,
            NULL,
            0,
            NULL,
            NULL);
        if (Pak_ExecuteCommandSync() == 0) {
            if (gPak_InitPort_State == 0) {
                memcpy(active_id, handles[0].id, 0x20);
            }
            return INPUT_PAK_STATUS_PORT_READY;
        }
        if (gPak_InitPort_State == 0) {
            memset(active_id, 0, 0x20);
        }
        Pak_QueueAsyncRequest(
            INPUT_PAK_CMD_MOTOR_INIT,
            &handles[gPak_InitPort_State],
            gPak_InitPort_State,
            NULL,
            NULL,
            0,
            NULL,
            NULL);
        if (Pak_ExecuteCommandSync() == 0) {
            active_flags[gPak_InitPort_State] = 1;
            return INPUT_PAK_STATUS_PORT_REPAIRED;
        }
        Pak_QueueAsyncRequest(
            INPUT_PAK_CMD_GBPAK_INIT,
            &handles[gPak_InitPort_State],
            gPak_InitPort_State,
            NULL,
            NULL,
            0,
            NULL,
            NULL);
        if (Pak_ExecuteCommandSync() == 0) {
            return INPUT_PAK_STATUS_CORRUPT_ID;
        }
        if (Input_ReadPakAsyncStatus() == INPUT_PFS_ERR_DEVICE) {
            return INPUT_PAK_STATUS_RUMBLE_OR_DEVICE;
        }
        return INPUT_PAK_STATUS_NOPACK;

    default:
        return gPak_MapPfsError_State;
    }
}

s32 Pak_QueueAsyncRequest(u16 cmd, void *pfs, s32 file_no, s32 *company_code, u8 *game_code, s32 data_size, u16 *buffer, s32 *out_status) {
    InputPakAsyncRequest *req = Input_GetPakAsyncRequest();

    if (gInput_PollSiAndPak_Flag_2 != 0U) {
        return 0;
    }
    req->pfs = pfs;
    req->file_no = file_no;
    req->company_code = company_code;
    req->game_code = game_code;
    req->data_size = data_size;
    req->buffer = buffer;
    req->out_status = out_status;
    gInput_PakAsyncStatus = 0;
    gInput_PollSiAndPak_Flag_2 = cmd;
    req->cmd = cmd;
    return 1;
}

u32 Pak_ScanDirectory(void) {
    s16 *detected = Input_GetContPakDetected();
    u16 *cached = Input_GetContPakCachedDetected();
    s16 *port_avail = Input_GetPakPortAvailable();
    s32 i;

    gPak_MapPfsError_State = 0;
    if (gPak_ScanDirectory_Flag_1 != 0) {
        gPak_MapPfsError_State = INPUT_PAK_STATUS_NO_CONT;
        return INPUT_PAK_STATUS_NO_CONT;
    }
    if (gPak_ScanDirectory_Flag_3 == 0U) {
        gPak_MapPfsError_State = INPUT_PAK_STATUS_NO_EXPANSION;
        return INPUT_PAK_STATUS_NO_EXPANSION;
    }
    Pak_EnumerateFiles();
    for (i = 0; i < 4; i++) {
        cached[i] = (u16)detected[i];
    }
    if (cached[0] == 0U) {
        gPak_MapPfsError_State = INPUT_PAK_STATUS_NO_CONT;
        return INPUT_PAK_STATUS_NO_CONT;
    }
    if (gPak_MapPfsError_State == INPUT_PAK_STATUS_FULL && gPak_ScanDirectory_Flag_2 == 1) {
        gPak_MapPfsError_State = 0;
    }
    if (gPak_MapPfsError_State != 0U) {
        return gPak_MapPfsError_State;
    }
    if (port_avail[0] == 1) {
        if ((Pak_ClearFileTable() & 0xFFFF) != 0 && gPak_ScanDirectory_Flag_2 == 0) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_FULL;
            return INPUT_PAK_STATUS_FULL;
        }
        return gPak_MapPfsError_State;
    }
    gPak_MapPfsError_State = INPUT_PAK_STATUS_ERR_0F;
    return gPak_MapPfsError_State;
}

s32 Pak_IsSlotValidGameNote(s32 slot_idx) {
    InputPakSlotInfo *slots = Input_GetPakSlots();
    InputPfsFileState *states = Input_GetPfsFileStates();

    if (slots[slot_idx].occupied == 0U) {
        return 0;
    }
    if (states[slot_idx].game_code != 0x4E4F3745U || states[slot_idx].company_code != 0x3639U) {
        return 0;
    }
    if (gPak_IsSlotValidGameNote_Flag != 0U) {
        return 1;
    }
    if (strcmp(slots[slot_idx].game_name, Input_GetPakNoteNameBuf()) == 0
        && strcmp(slots[slot_idx].ext_name, kStr_Str_2520) == 0) {
        return 1;
    }
    return 0;
}

u32 Pak_ReadAndVerifyNote(void) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    u16 *save_buf = Input_GetSaveBufferPtr();

    gPak_MapPfsError_State = 0;
    Pak_QueueAsyncRequest(
        INPUT_PAK_CMD_PFS_RW_FILE,
        &handles[gPak_InitPort_State],
        (s16)gPak_ReadAndVerifyNote_State,
        NULL,
        NULL,
        gPak_ClearFileTable_State_2,
        save_buf,
        NULL);
    if (Pak_ExecuteCommandSync() != 0) {
        return (u32)Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFFU;
    }
    if ((Save_ComputeCrc16(Input_U16PtrToU8Ptr(save_buf + 1), gPak_ClearFileTable_State_2 - 2) & 0xFFFFU) != save_buf[0]) {
        gInput_PakAsyncStatus = (u32)-1;
        gPak_MapPfsError_State = INPUT_PAK_STATUS_CRC_FAIL;
    }
    return gPak_MapPfsError_State;
}

s32 Pak_WriteOrCreateNote(void) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    InputPakSlotInfo *slots = Input_GetPakSlots();
    InputPfsFileState *states = Input_GetPfsFileStates();
    u8 *ascii_name = gInput_PakAsciiNameBuf;
    u8 *ext_ascii = gInput_PakNoteExtBuf;
    u16 *save_buf;

    gPak_MapPfsError_State = 0;
    Pak_N64CodeToAscii(Input_U8PtrToS8Ptr(ascii_name), Input_U8PtrToS8Ptr(gInput_PakNoteNameBuf), 0x10);
    Pak_N64CodeToAscii(Input_U8PtrToS8Ptr(ext_ascii), gInput_PakExtCodeBuf, 4);
    if (slots[gPak_ReadAndVerifyNote_State].occupied != 0U) {
            Pak_QueueAsyncRequest(
                INPUT_PAK_CMD_PFS_DELETE_FILE,
                &handles[gPak_InitPort_State],
                (s16)states[gPak_ReadAndVerifyNote_State].company_code,
                (OpaquePtr)(uintptr_t)(u32)((s32)states[gPak_ReadAndVerifyNote_State].game_code),
                Input_CharPtrToU8Ptr(states[gPak_ReadAndVerifyNote_State].game_name),
                (s32)(uintptr_t)(states[gPak_ReadAndVerifyNote_State].ext_name),
                NULL,
                NULL);
        if (Pak_ExecuteCommandSync() != 0) {
            return Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFF;
        }
    }
    Pak_QueueAsyncRequest(
        INPUT_PAK_CMD_PFS_ALLOC_FILE,
        &handles[gPak_InitPort_State],
        0x3639,
        (OpaquePtr)(uintptr_t)(u32)(0x4E4F3745),
        ascii_name,
        (s32)(uintptr_t)(ext_ascii),
        (OpaquePtr)(uintptr_t)(u32)(gPak_ClearFileTable_State_2),
        &gPak_ReadAndVerifyNote_State);
    if (Pak_ExecuteCommandSync() != 0) {
        return Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFF;
    }
    save_buf = Input_GetSaveBufferPtr();
    save_buf[0] = (u16)Save_ComputeCrc16(Input_U16PtrToU8Ptr(save_buf + 1), gPak_ClearFileTable_State_2 - 2);
    Pak_QueueAsyncRequest(
        INPUT_PAK_CMD_PFS_RW_FILE,
        &handles[gPak_InitPort_State],
        (s16)gPak_ReadAndVerifyNote_State,
        (OpaquePtr)(uintptr_t)(u32)(1),
        NULL,
        gPak_ClearFileTable_State_2,
        save_buf,
        NULL);
    if (Pak_ExecuteCommandSync() != 0) {
        return Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFF;
    }
    Pak_QueueAsyncRequest(
        INPUT_PAK_CMD_PFS_FIND_FILE,
        &handles[gPak_InitPort_State],
        0x3639,
        (OpaquePtr)(uintptr_t)(u32)(0x4E4F3745),
        ascii_name,
        (s32)(uintptr_t)(ext_ascii),
        (OpaquePtr)(&gPak_ReadAndVerifyNote_State),
        NULL);
    if (Pak_ExecuteCommandSync() != 0) {
        return Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFF;
    }
    return (s32)(Pak_ReadAndVerifyNote() & 0xFFFFU);
}

void *Pak_GetSlotNoteName(s32 slot_idx) {
    InputPakSlotInfo *slots = Input_GetPakSlots();
    u32 idx = (u32)slot_idx & 0xFFFFU;

    if (idx >= 0x10U || slots[idx].occupied == 0U) {
        return Text_GetStringPtr(0x3004, NULL);
    }
    return slots[idx].game_name;
}

void *Pak_GetSlotNoteExt(s32 slot_idx) {
    InputPakSlotInfo *slots = Input_GetPakSlots();
    u32 idx = (u32)slot_idx & 0xFFFFU;

    if (idx < 0x10U) {
        return slots[idx].ext_name;
    }
    return Text_GetStringPtr(3, NULL);
}

s32 Pak_GetSlotBlockCount(s32 slot_idx) {
    InputPfsFileState *states = Input_GetPfsFileStates();
    u32 idx = (u32)slot_idx & 0xFFFFU;

    if (idx < 0x10U) {
        return (s32)((states[idx].file_size >> 8) & 0xFFFFU);
    }
    return 0;
}

s32 Pak_IsSlotOccupied(s32 slot_idx) {
    InputPakSlotInfo *slots = Input_GetPakSlots();
    u32 idx = (u32)slot_idx & 0xFFFFU;

    if (idx >= 0x10U || slots[idx].occupied == 0U) {
        return 0;
    }
    return 1;
}

s32 Pak_GetFreeBlocks(void) {
    return (gPak_GetFreeBlocks_Block / 256) & 0xFFFF;
}

u32 Pak_FormatCard(void) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    u32 port_status;

    gPak_InitPort_State = 0;
    port_status = Pak_VerifyAndSelectActivePort() & 0xFFFFU;
    switch ((InputPakStatusCode)port_status) {
    case INPUT_PAK_STATUS_RUMBLE_OR_DEVICE:
        gPak_MapPfsError_State = INPUT_PAK_STATUS_DEVICE_ALT;
        break;
    case INPUT_PAK_STATUS_ID_FATAL:
        Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_REPAIR_ID, &handles[gPak_FormatCard_State], 0, NULL, NULL, 0, NULL, NULL);
        Pak_ExecuteCommandSync();
        if (gInput_PakAsyncStatus == INPUT_PFS_ERR_ID_FATAL) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_REPAIR_FAIL;
            return INPUT_PAK_STATUS_REPAIR_FAIL;
        }
        if ((Pak_VerifyAndSelectActivePort() & 0xFFFFU) == INPUT_PAK_STATUS_NEW_PACK) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_REPAIR_NEW;
            return INPUT_PAK_STATUS_REPAIR_NEW;
        }
        break;
    default:
        break;
    }
    return gPak_MapPfsError_State;
}

u32 Pak_DeleteSlot(s32 slot_idx) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    InputPakSlotInfo *slots = Input_GetPakSlots();
    InputPfsFileState *states = Input_GetPfsFileStates();

    gPak_ReadAndVerifyNote_State = (s32)((u32)slot_idx & 0xFFFFU);
    gPak_MapPfsError_State = INPUT_PAK_STATUS_DELETE_OK;
    if ((Pak_VerifyAndSelectActivePort() & 0xFFFFU) == 0U) {
        if (slots[gPak_ReadAndVerifyNote_State].occupied == 0U) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_SLOT_EMPTY;
            return INPUT_PAK_STATUS_SLOT_EMPTY;
        }
        Pak_QueueAsyncRequest(
            INPUT_PAK_CMD_PFS_DELETE_FILE,
            &handles[gPak_InitPort_State],
            (s32)states[gPak_ReadAndVerifyNote_State].company_code,
            (OpaquePtr)(uintptr_t)(u32)((s32)states[gPak_ReadAndVerifyNote_State].game_code),
            Input_CharPtrToU8Ptr(states[gPak_ReadAndVerifyNote_State].game_name),
            (s32)(uintptr_t)(states[gPak_ReadAndVerifyNote_State].ext_name),
            NULL,
            NULL);
        if (Pak_ExecuteCommandSync() != 0) {
            return (u32)Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFFU;
        }
        states[gPak_ReadAndVerifyNote_State].file_size = 0;
        if ((Pak_VerifyAndSelectActivePort() & 0xFFFFU) == 0U) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_DELETE_OK;
            return INPUT_PAK_STATUS_DELETE_OK;
        }
    }
    return gPak_MapPfsError_State;
}

u32 Pak_LoadSlot(s32 slot_idx) {
    gPak_MapPfsError_State = INPUT_PAK_STATUS_LOAD_OK;
    gPak_ReadAndVerifyNote_State = (s32)((u32)slot_idx & 0xFFFFU);
    if ((Pak_VerifyAndSelectActivePort() & 0xFFFFU) == 0U) {
        if (Pak_IsSlotValidGameNote(gPak_ReadAndVerifyNote_State) == 0 || gPak_ReadAndVerifyNote_State >= 0x10) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_SLOT_INVALID;
            return INPUT_PAK_STATUS_SLOT_INVALID;
        }
        if ((Pak_ReadAndVerifyNote() & 0xFFFFU) == 0U) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_LOAD_OK;
            return INPUT_PAK_STATUS_LOAD_OK;
        }
    }
    return gPak_MapPfsError_State;
}

u32 Pak_SaveSlot(s32 slot_idx) {
    InputPakSlotInfo *slots = Input_GetPakSlots();
    InputPfsFileState *states = Input_GetPfsFileStates();

    gPak_MapPfsError_State = INPUT_PAK_STATUS_SAVE_OK;
    gPak_ReadAndVerifyNote_State = (s32)((u32)slot_idx & 0xFFFFU);
    if ((Pak_VerifyAndSelectActivePort() & 0xFFFFU) == 0U) {
        if (slots[gPak_ReadAndVerifyNote_State].occupied != 0U) {
            if (Pak_IsSlotValidGameNote(gPak_ReadAndVerifyNote_State) == 0) {
                gPak_MapPfsError_State = INPUT_PAK_STATUS_SLOT_FOREIGN;
                return INPUT_PAK_STATUS_SLOT_FOREIGN;
            }
            memcpy(gInput_PakNoteExtBuf, states[gPak_ReadAndVerifyNote_State].ext_name, 4);
            Pak_AsciiToN64Code(Input_S8PtrToU8Ptr(gInput_PakExtCodeBuf), Input_U8PtrToS8Ptr(gInput_PakNoteExtBuf), 4);
        }
        if ((Pak_ClearFileTable() & 0xFFFF) != 0) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_FULL;
            return INPUT_PAK_STATUS_FULL;
        }
        if ((Pak_WriteOrCreateNote() & 0xFFFF) == 0 && (Pak_VerifyAndSelectActivePort() & 0xFFFFU) == 0U) {
            gPak_MapPfsError_State = INPUT_PAK_STATUS_SAVE_OK;
            return INPUT_PAK_STATUS_SAVE_OK;
        }
    }
    return gPak_MapPfsError_State;
}

u32 Pak_DetectConnectedPaks(void) {
    s16 *detected = Input_GetContPakDetected();
    InputContPad *pads = Input_GetContPads();
    InputContStatus *statuses = Input_GetContStatuses();

    for (gPak_InitPort_State = 0; gPak_InitPort_State < 4; gPak_InitPort_State++) {
        detected[gPak_InitPort_State] = 0;
        if (pads[gPak_InitPort_State].errno_val == 0U
            && ((s32)gPak_EnumerateFiles_Buffer[0] >> gPak_InitPort_State) != 0
            && (statuses[gPak_InitPort_State].type & 0x1F07U) == 5U) {
            detected[gPak_InitPort_State] = 1;
        }
    }
    return gPak_MapPfsError_State;
}

u32 Pak_EnumerateFiles(void) {
    s16 *detected = Input_GetContPakDetected();
    s16 *port_avail = Input_GetPakPortAvailable();
    u16 *active_flags = Input_GetContActiveFlags();
    s16 *unused_timers = Input_GetContUnusedTimers();
    InputContStatus *statuses = Input_GetContStatuses();
    s32 found_primary = -1;

    gInput_PakExtCodeBuf[0] = 0;
    gPak_EnumerateFiles_State_3 = 0;
    gPak_EnumerateFiles_State_4 = 0;
    gPak_EnumerateFiles_State_5 = 0;
    gPak_EnumerateFiles_State_2 = 0;
    gPak_EnumerateFiles_State_1 = -1;
    gPak_FormatCard_State = -1;
    Pak_QueueAsyncRequest(INPUT_PAK_CMD_CONT_QUERY, NULL, 0, NULL, NULL, 0, NULL, NULL);
    Pak_ExecuteCommandSync();
    for (gPak_InitPort_State = 0; gPak_InitPort_State < 4; gPak_InitPort_State++) {
        s16 port = gPak_InitPort_State;

        detected[port] = 0;
        port_avail[port] = 0;
        active_flags[port] = 0;
        unused_timers[port] = 0;
        if (statuses[port].errno_val == 0U && ((s32)gPak_EnumerateFiles_Buffer[0] >> port) != 0) {
            if ((statuses[port].type & 0x1F07U) != 5U || ((detected[port] = 1), (statuses[port].status & 1U) != 0U)) {
                u32 fmt_status = Pak_FormatAndRepairPort() & 0xFFFFU;

                switch ((InputPakStatusCode)fmt_status) {
                case INPUT_PAK_STATUS_PORT_READY:
                    if (found_primary != 0 && port == 0) {
                        found_primary = 0;
                        port_avail[0] = 1;
                        if ((Pak_VerifyAndSelectActivePort() & 0xFFFFU) == 0U && (Pak_ClearFileTable() & 0xFFFF) != 0) {
                            gPak_MapPfsError_State = INPUT_PAK_STATUS_FULL;
                        }
                    }
                    break;
                case INPUT_PAK_STATUS_PORT_REPAIRED:
                    Pak_QueueAsyncRequest(
                        INPUT_PAK_CMD_MOTOR_INIT,
                        &Input_GetPfsHandles()[port],
                        (u16)port,
                        NULL,
                        NULL,
                        0,
                        NULL,
                        NULL);
                    Pak_ExecuteCommandSync();
                    break;
                case INPUT_PAK_STATUS_ID_FATAL:
                    if (port == 0) {
                        return (u32)Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFFU;
                    }
                    break;
                case INPUT_PAK_STATUS_NEW_PACK:
                default:
                    if (port == 0) {
                        return fmt_status;
                    }
                    break;
                }
            }
        }
    }
    if (found_primary == 0) {
        gPak_InitPort_State = 0;
    } else {
        gPak_MapPfsError_State = INPUT_PAK_STATUS_NOPACK;
    }
    return gPak_MapPfsError_State;
}

u32 Pak_VerifyAndSelectActivePort(void) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    InputPakSlotInfo *slots = Input_GetPakSlots();
    InputPfsFileState *states = Input_GetPfsFileStates();
    u8 *ascii_name = gInput_PakAsciiNameBuf;
    u8 *ext_ascii = gInput_PakNoteExtBuf;
    s32 slot_idx;

    gPak_InitPort_State = 0;
    gPak_ClearFileTable_State_1 = -1;
    if ((Pak_InitPort() & 0xFFFFU) != 0U) {
        return gPak_MapPfsError_State;
    }
    Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_INIT_PAK, &handles[0], 0, NULL, NULL, 0, NULL, NULL);
    if (Pak_ExecuteCommandSync() != 0) {
        return (u32)Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFFU;
    }
    Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_NUM_FILES, &handles[0], (s32)(uintptr_t)(&gPak_ClearFileTable_Block_1), &gPak_ClearFileTable_Block_2, NULL, 0, NULL, NULL);
    if (Pak_ExecuteCommandSync() != 0) {
        return (u32)Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFFU;
    }
    Pak_QueueAsyncRequest(INPUT_PAK_CMD_PFS_FREE_BLOCKS, &handles[0], (s32)(uintptr_t)(&gPak_GetFreeBlocks_Block), NULL, NULL, 0, NULL, NULL);
    if (Pak_ExecuteCommandSync() != 0) {
        return (u32)Pak_MapPfsError(Input_ReadPakAsyncStatus()) & 0xFFFFU;
    }
    for (slot_idx = 0; slot_idx < 0x10; slot_idx++) {
        s32 sync_res;

        Pak_QueueAsyncRequest(
            INPUT_PAK_CMD_PFS_FILE_STATE,
            &handles[0],
            slot_idx,
            (OpaquePtr)(&states[slot_idx]),
            NULL,
            0,
            NULL,
            NULL);
        sync_res = Pak_ExecuteCommandSync();
        if (sync_res == INPUT_PFS_ERR_INVALID) {
            s32 c;

            slots[slot_idx].occupied = 0;
            for (c = 0xF; c >= 0; c--) {
                slots[slot_idx].game_name[c] = ' ';
            }
            slots[slot_idx].game_name[0x10] = '\0';
            for (c = 3; c >= 0; c--) {
                slots[slot_idx].ext_name[c] = ' ';
            }
            slots[slot_idx].ext_name[4] = '\0';
            states[slot_idx].file_size = 0;
            gInput_PakAsyncStatus = 0;
        } else if (sync_res == 0) {
            slots[slot_idx].occupied = 1;
            Pak_AsciiToN64Code(Input_CharPtrToU8Ptr(slots[slot_idx].game_name), Input_CharPtrToS8Ptr(states[slot_idx].game_name), 0x10);
            Pak_AsciiToN64Code(Input_CharPtrToU8Ptr(slots[slot_idx].ext_name), Input_CharPtrToS8Ptr(states[slot_idx].ext_name), 4);
        } else {
            return (u32)Pak_MapPfsError(sync_res) & 0xFFFFU;
        }
    }
    if (gPak_IsSlotValidGameNote_Flag != 0U) {
        s32 done;

        gInput_PakExtCodeBuf[0] = 'A';
        Pak_N64CodeToAscii(Input_U8PtrToS8Ptr(ascii_name), Input_U8PtrToS8Ptr(gInput_PakNoteNameBuf), 0x10);
        Pak_N64CodeToAscii(Input_U8PtrToS8Ptr(ext_ascii), gInput_PakExtCodeBuf, 4);
        done = 0;
        while (done == 0) {
            s16 i;

            done = 1;
            for (i = 0; i < 0x10; i++) {
                if (slots[i].occupied != 0U
                    && states[i].game_code == 0x4E4F3745U
                    && states[i].company_code == 0x3639U
                    && strcmp(slots[i].game_name, Input_GetPakAsciiNameBuf()) != 0) {
                    s8 ext_ch = states[i].ext_name[0];

                    if (ext_ch == (s8)ext_ascii[0]) {
                        done = 0;
                        ext_ascii[0] = (u8)(ext_ch + 1);
                        break;
                    }
                    gPak_ClearFileTable_State_1 = i;
                }
            }
        }
        Pak_AsciiToN64Code(Input_S8PtrToU8Ptr(gInput_PakExtCodeBuf), Input_U8PtrToS8Ptr(ext_ascii), 4);
    }
    gPak_MapPfsError_State = 0;
    return 0U;
}
