/* Modular unit level/mem: Mem_CopyAndAdvance. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

void *Mem_CopyAndAdvance(void *dst, void *src, s32 len) {
    memcpy(dst, src, (size_t)len);
    return StageMenu_OffsetPtr(dst, len);
}
