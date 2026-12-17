/* Modular unit input/save: Save_ComputeCrc16, Save_PrepareBufferAndName. */

#include "game_api.h"
#include "input/controller_and_save.h"

u32 Save_ComputeCrc16(u8 *data, s32 byte_count) {
    const u8 *cursor = data;
    s32 remaining = byte_count;
    u32 crc = 0xFFFFU;
    u32 inverted;

    if (remaining == 0) {
        return 0U;
    }
    do {
        u8 cur_byte = *cursor++;
        u32 bit_idx;

        for (bit_idx = 0; bit_idx < 8U; bit_idx++) {
            if ((crc & 1U) != (u32)(cur_byte & 1U)) {
                crc = (crc >> 1) ^ 0x8408U;
            } else {
                crc >>= 1;
            }
            cur_byte >>= 1;
        }
        remaining--;
    } while (remaining != 0);
    inverted = ~crc;
    return ((inverted << 8) | ((inverted >> 8) & 0xFFU)) & 0xFFFFU;
}

void Save_PrepareBufferAndName(s32 unused_param, u16 *save_buf, s32 byte_size) {
    s8 ascii_buf[16];
    char *note_name = Input_GetPakNoteNameBuf();
    char *dot_pos;
    s32 padded;

    Input_SetSaveBufferPtr(save_buf);
    padded = (byte_size + 0xFF >= 0) ? (byte_size + 0xFF) : (byte_size + 0x1FE);
    gPak_ClearFileTable_State_2 = (padded >> 8) << 8;
    gSave_PrepareBufferAndName_State = ((gPak_ClearFileTable_State_2 < 0) ? (gPak_ClearFileTable_State_2 + 0xFF) : gPak_ClearFileTable_State_2) >> 8;
    sprintf(note_name, kStr_s_24E0, (OpaquePtr)(uintptr_t)(u32)(unused_param));
    gPak_IsSlotValidGameNote_Flag = 0;
    dot_pos = strchr(note_name, '.');
    if (dot_pos != NULL) {
        *dot_pos = '\0';
        gPak_IsSlotValidGameNote_Flag = 1;
    }
    Pak_N64CodeToAscii(ascii_buf, Input_U8PtrToS8Ptr(gInput_PakNoteNameBuf), 0x10);
    Pak_AsciiToN64Code(gInput_PakNoteNameBuf, ascii_buf, 0x10);
}
