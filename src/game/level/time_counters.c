/* Modular unit level/time_counters: TimeCounter_Init, TimeCounter_Reset, TimeCounter_AddTicks and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

s32 TimeCounter_Init(void *counter_ptr, s8 ticks_per_unit) {
    StageTimeCounter *counter = (StageTimeCounter *)counter_ptr;

    if (counter == NULL) {
        return 0;
    }
    counter->ticks_per_unit = ticks_per_unit;
    return TimeCounter_Reset(counter);
}

s32 TimeCounter_Reset(void *counter_ptr) {
    StageTimeCounter *counter = (StageTimeCounter *)counter_ptr;

    if (counter == NULL) {
        return 0;
    }
    counter->major_units = 0;
    counter->minor_units = 0;
    counter->sub_ticks = 0;
    return 1;
}

void TimeCounter_AddTicks(void *counter_ptr, s32 delta_ticks) {
    StageTimeCounter *counter = (StageTimeCounter *)counter_ptr;
    s32 new_ticks;
    s32 ticks_per_unit;

    if (counter == NULL) {
        return;
    }
    ticks_per_unit = (s32)counter->ticks_per_unit;
    new_ticks = (s32)counter->sub_ticks + delta_ticks;
    while (new_ticks >= ticks_per_unit) {
        new_ticks -= ticks_per_unit;
        counter->minor_units++;
        if (counter->minor_units >= 60) {
            counter->minor_units = 0;
            counter->major_units++;
        }
    }
    while (new_ticks < 0) {
        new_ticks += ticks_per_unit;
        counter->minor_units--;
        if (counter->minor_units < 0) {
            if (counter->major_units > 0) {
                counter->minor_units = 59;
                counter->major_units--;
            } else {
                counter->minor_units = 0;
                new_ticks = 0;
                break;
            }
        }
    }
    counter->sub_ticks = (s16)new_ticks;
}

void TimeCounter_SetMinutesAndSeconds(void *counter_ptr, s32 major_units, s8 minor_offset) {
    StageTimeCounter *counter = (StageTimeCounter *)counter_ptr;
    s32 mins = major_units;
    s32 secs = (s32)minor_offset;

    if (counter == NULL) {
        return;
    }
    while (secs >= 60) {
        secs -= 60;
        mins++;
    }
    while (secs < 0) {
        if (mins > 0) {
            secs += 60;
            mins--;
        } else {
            secs = 0;
        }
    }
    counter->major_units = mins;
    counter->minor_units = (s8)secs;
    counter->sub_ticks = 0;
}

void TimeCounter_FormatString(void *counter_ptr, s8 *out_text) {
    StageTimeCounter *counter = (StageTimeCounter *)counter_ptr;
    s32 mins;
    s32 secs;

    if ((counter == NULL) || (out_text == NULL)) {
        return;
    }
    mins = counter->major_units;
    secs = (s32)counter->minor_units;
    if (mins >= 60) {
        sprintf(StageActors_ToCharPtr(out_text), kStr_d_02d_02d_2CF0, mins / 60, mins % 60, secs);
        return;
    }
    sprintf(StageActors_ToCharPtr(out_text), kStr_d_02d_2D00, mins, secs);
}

void *TimeCounter_FormatGlobalBuffer(void *counter_ptr) {
    s8 *buf = StageActors_GetTimeFormatBuffer();

    TimeCounter_FormatString(counter_ptr, buf);
    return buf;
}

s32 TwineTimeCounter_ToTotalTicks(void *counter_ptr) {
    StageTimeCounter *counter = (StageTimeCounter *)counter_ptr;

    if (counter == NULL) {
        return 0;
    }
    return (s32)(s16)((counter->major_units * 60) + (s32)counter->minor_units);
}

s32 TimeCounter_CompareGreater(void *lhs_counter_ptr, void *rhs_counter_ptr) {
    StageTimeCounter *lhs = (StageTimeCounter *)lhs_counter_ptr;
    StageTimeCounter *rhs = (StageTimeCounter *)rhs_counter_ptr;

    if ((lhs == NULL) || (rhs == NULL)) {
        return 0;
    }
    if (lhs->major_units != rhs->major_units) {
        return (lhs->major_units > rhs->major_units) ? 1 : 0;
    }
    if (lhs->minor_units != rhs->minor_units) {
        return (lhs->minor_units > rhs->minor_units) ? 1 : 0;
    }
    return (lhs->sub_ticks > rhs->sub_ticks) ? 1 : 0;
}

void TimeCounter_Add(void *dst_counter_ptr, void *src_counter_ptr) {
    StageTimeCounter *dst = (StageTimeCounter *)dst_counter_ptr;
    StageTimeCounter *src = (StageTimeCounter *)src_counter_ptr;

    if ((dst == NULL) || (src == NULL)) {
        return;
    }
    dst->major_units += src->major_units;
    TimeCounter_AddTicks(dst, ((s32)src->minor_units * (s32)dst->ticks_per_unit) + (s32)src->sub_ticks);
}

void TimeCounter_Copy(void *dst_counter_ptr, void *src_counter_ptr) {
    StageTimeCounter *dst = (StageTimeCounter *)dst_counter_ptr;
    StageTimeCounter *src = (StageTimeCounter *)src_counter_ptr;

    if ((dst == NULL) || (src == NULL)) {
        return;
    }
    dst->major_units = src->major_units;
    dst->sub_ticks = src->sub_ticks;
    dst->minor_units = src->minor_units;
    dst->ticks_per_unit = src->ticks_per_unit;
}
