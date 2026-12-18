/* Modular unit math/text_banks: Text_LoadLanguageBank, Text_GetCurrentLanguage, Text_GetStringPtr. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

s32 Text_LoadLanguageBank(s32 language_id) {
    u8 *bank_buf = MathUtil_GetLangBankBuffer();
    s32 rom_addr;

    switch ((TwineLanguageId)(language_id & 0xFFFF)) {
    case TWINE_LANG_GERMAN:
        gText_LoadLanguageBank_State = TWINE_LANG_GERMAN;
        rom_addr = MathUtil_RomSymAsS32(&gRom_TextBankGermanStart);
        break;
    case TWINE_LANG_FRENCH:
        gText_LoadLanguageBank_State = TWINE_LANG_FRENCH;
        rom_addr = MathUtil_RomSymAsS32(&gRom_TextBankFrenchStart);
        break;
    case TWINE_LANG_ENGLISH:
    default:
        gText_LoadLanguageBank_State = TWINE_LANG_ENGLISH;
        rom_addr = MathUtil_RomSymAsS32(&gRom_TextBankEnglishStart);
        break;
    }

    Dma_RomReadSync(bank_buf, rom_addr, (u32)gBoot_InitSystemAndMemory_State_4);
    gText_GetStringPtr_State_1 = (s32)MathUtil_GetLangSectionAddr(0U);
    gText_GetStringPtr_State_2 = MathUtil_GetLangSectionAddr(0xBA8U);
    gText_GetStringPtr_State_3 = MathUtil_GetLangSectionAddr(0xDF0U);
    gText_GetStringPtr_State_4 = MathUtil_GetLangSectionAddr(0xEA0U);
    gText_GetStringPtr_State_5 = MathUtil_GetLangSectionAddr(0xF90U);
    gText_GetStringPtr_State_6 = MathUtil_GetLangSectionAddr(0x106CU);
    gText_GetStringPtr_State_7 = MathUtil_GetLangSectionAddr(0x1334U);
    gText_GetStringPtr_State_8 = MathUtil_GetLangSectionAddr(0xF34U);
    gText_GetStringPtr_State_9 = MathUtil_GetLangSectionAddr(0x12B0U);
    gText_GetStringPtr_State_10 = MathUtil_GetLangSectionAddr(0x110CU);
    gText_GetStringPtr_State_11 = MathUtil_GetLangSectionAddr(0x13ACU);
    return 1;
}

u32 Text_GetCurrentLanguage(void) {
    return (u32)gText_LoadLanguageBank_State;
}

void *Text_GetStringPtr(s32 string_id, void *context) {
    u32 entry_idx = (u32)(string_id & 0xFFF);
    u32 table_addr = 0U;
    u32 table_limit = 0U;

    switch ((TwineTextBankGroup)(string_id & 0xF000)) {
    case TWINE_TEXT_GROUP_0:
        table_addr = (u32)gText_GetStringPtr_State_1;
        table_limit = 0x2EAU;
        break;
    case TWINE_TEXT_GROUP_1:
        table_addr = gText_GetStringPtr_State_2;
        table_limit = 0x92U;
        break;
    case TWINE_TEXT_GROUP_2:
        table_addr = gText_GetStringPtr_State_3;
        table_limit = 0x2CU;
        break;
    case TWINE_TEXT_GROUP_3:
        table_addr = gText_GetStringPtr_State_4;
        table_limit = 0x25U;
        break;
    case TWINE_TEXT_GROUP_4:
        if (entry_idx < 0x23U) {
            return MathUtil_GetCustomStringBuffer((s32)entry_idx);
        }
        return Text_GetStringPtr(3, context);
    case TWINE_TEXT_GROUP_6:
        table_addr = gText_GetStringPtr_State_5;
        table_limit = 0x38U;
        break;
    case TWINE_TEXT_GROUP_7:
        table_addr = gText_GetStringPtr_State_7;
        table_limit = 0x1EU;
        break;
    case TWINE_TEXT_GROUP_8:
        table_addr = gText_GetStringPtr_State_8;
        table_limit = 0x17U;
        break;
    case TWINE_TEXT_GROUP_9:
        table_addr = gText_GetStringPtr_State_9;
        table_limit = 0x21U;
        break;
    case TWINE_TEXT_GROUP_A:
        table_addr = gText_GetStringPtr_State_6;
        table_limit = 0x38U;
        break;
    case TWINE_TEXT_GROUP_B:
        table_addr = gText_GetStringPtr_State_10;
        table_limit = 0x6DU;
        break;
    case TWINE_TEXT_GROUP_C:
        table_addr = gText_GetStringPtr_State_11;
        table_limit = 0x78U;
        break;
    default:
        return Text_GetStringPtr(3, context);
    }

    if ((entry_idx < table_limit) && (table_addr != 0U)) {
        u32 *offsets = MathUtil_GetLangTableAt(table_addr);

        return MathUtil_GetLangBankBuffer() + offsets[entry_idx];
    }
    return Text_GetStringPtr(3, context);
}
