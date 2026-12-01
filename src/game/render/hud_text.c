/* Modular unit render/hud_text: HudText_MeasureLineWidth, HudText_WrapAndMeasureLines, HudText_FormatWrappedText and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

s32 HudText_MeasureLineWidth(s16 max_width) {
    RenderClipVertex *buf_a = Render_GetClipBufA();
    s32 i;
    s16 count = max_width;

    gHudText_MeasureLineWidth_Counter_4 = 0;
    gHudText_MeasureLineWidth_Counter_3 = 0;
    gHudText_MeasureLineWidth_Counter_2 = 0;
    gHudText_MeasureLineWidth_Counter_1 = 0;

    for (i = 0; i < (s32)count; i++) {
        f32 vx = buf_a[i].x;
        f32 vy = buf_a[i].y;
        if (vx < kConstFloat_Render_0754) {
            gHudText_MeasureLineWidth_Counter_4++;
        } else if (kConstFloat_Render_0750 < vx) {
            gHudText_MeasureLineWidth_Counter_2++;
        }
        if (vy < kConstFloat_Render_075C) {
            gHudText_MeasureLineWidth_Counter_1++;
        } else if (kConstFloat_Render_0758 < vy) {
            gHudText_MeasureLineWidth_Counter_3++;
        }
    }

    if (((s16)gHudText_MeasureLineWidth_Counter_1 + (s16)gHudText_MeasureLineWidth_Counter_2 + (s16)gHudText_MeasureLineWidth_Counter_3 + (s16)gHudText_MeasureLineWidth_Counter_4) == 0) {
        Render_SetClipOutputPtr(buf_a);
        return (s32)count;
    }

    if (((s16)gHudText_MeasureLineWidth_Counter_1 == count) ||
        ((s16)gHudText_MeasureLineWidth_Counter_2 == count) ||
        ((s16)gHudText_MeasureLineWidth_Counter_3 == count) ||
        ((s16)gHudText_MeasureLineWidth_Counter_4 == count)) {
        return 0;
    }

    {
        s16 pass = 2;
        s8 out_flags[16];
        Render_SetClipSrcPtr(buf_a);
        Render_SetClipOutputPtr(buf_a);
        Render_SetClipDstPtr(Render_GetClipBufB());

        do {
            s32 clip_active = 0;
            f32 clip_bound = 0.0f;
            s32 clip_axis_y = 0;
            RenderClipVertex *src = Render_GetClipSrcPtr();
            RenderClipVertex *dst = Render_GetClipDstPtr();

            switch ((HudClipStage)pass) {
            case HUD_CLIP_RIGHT:
                if ((s16)gHudText_MeasureLineWidth_Counter_2 != 0) {
                    clip_bound = kConstFloat_Render_0750;
                    clip_active = 1;
                    for (i = 0; i < (s32)count; i++) {
                        out_flags[i] = (clip_bound < src[i].x) ? 1 : 0;
                    }
                }
                break;
            case HUD_CLIP_BOTTOM:
                if ((s16)gHudText_MeasureLineWidth_Counter_3 != 0) {
                    clip_bound = kConstFloat_Render_0758;
                    clip_active = 1;
                    clip_axis_y = 1;
                    for (i = 0; i < (s32)count; i++) {
                        out_flags[i] = (clip_bound < src[i].y) ? 1 : 0;
                    }
                }
                break;
            case HUD_CLIP_X_MIN:
                if ((s16)gHudText_MeasureLineWidth_Counter_4 != 0) {
                    clip_bound = kConstFloat_Render_0754;
                    clip_active = 1;
                    for (i = 0; i < (s32)count; i++) {
                        out_flags[i] = (src[i].x < clip_bound) ? 1 : 0;
                    }
                }
                break;
            default:
                if ((s16)gHudText_MeasureLineWidth_Counter_1 != 0) {
                    clip_bound = kConstFloat_Render_075C;
                    clip_active = 1;
                    clip_axis_y = 1;
                    for (i = 0; i < (s32)count; i++) {
                        out_flags[i] = (src[i].y < clip_bound) ? 1 : 0;
                    }
                }
                break;
            }

            if (clip_active != 0) {
                s16 out_count = 0;
                s16 prev_idx = (s16)(count - 1);
                Render_SetClipCurPtr(&src[count]);

                for (i = 0; i < (s32)count; i++) {
                    if (out_flags[prev_idx] != out_flags[i]) {
                        RenderClipVertex *out_v = &dst[out_count];
                        RenderClipVertex *v_cur = &src[i];
                        RenderClipVertex *v_prev = &src[prev_idx];
                        if (clip_axis_y != 0) {
                            f32 t = (clip_bound - v_cur->y) / (v_prev->y - v_cur->y);
                            out_v->y = clip_bound;
                            out_v->x = v_cur->x + ((v_prev->x - v_cur->x) * t);
                            out_v->z = v_cur->z + ((v_prev->z - v_cur->z) * t);
                        } else {
                            f32 t = (clip_bound - v_cur->x) / (v_prev->x - v_cur->x);
                            out_v->x = clip_bound;
                            out_v->y = v_cur->y + ((v_prev->y - v_cur->y) * t);
                            out_v->z = v_cur->z + ((v_prev->z - v_cur->z) * t);
                        }
                        out_count++;
                    }
                    if (out_flags[i] == 0) {
                        dst[out_count] = src[i];
                        out_count++;
                    }
                    prev_idx = (s16)i;
                }

                count = out_count;
                Render_SetClipSwapPtr(dst);
                Render_SetClipDstPtr(src);
                Render_SetClipSrcPtr(dst);
            }
            pass++;
        } while (pass < 6);

        Render_SetClipOutputPtr(Render_GetClipSrcPtr());
    }

    return (s32)count;
}

s32 HudText_WrapAndMeasureLines(s16 max_width) {
    RenderClipVertex *buf_a = Render_GetClipBufA();
    f32 far_z = *Render_GetStageFogFovPtr();
    s32 i;
    s16 count = max_width;

    gHudText_WrapAndMeasureLines_Counter_2 = 0;
    gHudText_WrapAndMeasureLines_Counter_1 = 0;
    gHudText_MeasureLineWidth_Counter_4 = 0;
    gHudText_MeasureLineWidth_Counter_3 = 0;
    gHudText_MeasureLineWidth_Counter_2 = 0;
    gHudText_MeasureLineWidth_Counter_1 = 0;

    for (i = 0; i < (s32)count; i++) {
        f32 vz = buf_a[i].z;
        if (vz < 0.2f) {
            gHudText_WrapAndMeasureLines_Counter_1++;
        } else if (far_z < vz) {
            gHudText_WrapAndMeasureLines_Counter_2++;
        }
    }

    if (((s16)gHudText_WrapAndMeasureLines_Counter_1 + (s16)gHudText_WrapAndMeasureLines_Counter_2) == 0) {
        Render_SetClipOutputPtr(buf_a);
        return (s32)count;
    }

    if (((s16)gHudText_WrapAndMeasureLines_Counter_1 == count) || ((s16)gHudText_WrapAndMeasureLines_Counter_2 == count)) {
        return 0;
    }

    {
        s16 pass = 0;
        s8 out_flags[16];
        Render_SetClipSrcPtr(buf_a);
        Render_SetClipOutputPtr(buf_a);
        Render_SetClipDstPtr(Render_GetClipBufB());

        do {
            s32 clip_active = 0;
            f32 clip_bound = 0.0f;
            RenderClipVertex *src = Render_GetClipSrcPtr();
            RenderClipVertex *dst = Render_GetClipDstPtr();

            if (pass == 1) {
                if ((s16)gHudText_WrapAndMeasureLines_Counter_2 != 0) {
                    clip_bound = *Render_GetStageFogFovPtr();
                    clip_active = 1;
                    for (i = 0; i < (s32)count; i++) {
                        out_flags[i] = (clip_bound < src[i].z) ? 1 : 0;
                    }
                }
            } else if ((s16)gHudText_WrapAndMeasureLines_Counter_1 != 0) {
                clip_bound = 0.2f;
                clip_active = 1;
                for (i = 0; i < (s32)count; i++) {
                    out_flags[i] = (src[i].z < 0.2f) ? 1 : 0;
                }
            }

            if (clip_active != 0) {
                s16 out_count = 0;
                s16 prev_idx = (s16)(count - 1);
                Render_SetClipCurPtr(&src[count]);

                for (i = 0; i < (s32)count; i++) {
                    if (out_flags[prev_idx] != out_flags[i]) {
                        RenderClipVertex *out_v = &dst[out_count];
                        RenderClipVertex *v_cur = &src[i];
                        RenderClipVertex *v_prev = &src[prev_idx];
                        f32 t = (clip_bound - v_cur->z) / (v_prev->z - v_cur->z);
                        out_v->z = clip_bound;
                        out_v->x = v_cur->x + ((v_prev->x - v_cur->x) * t);
                        out_v->y = v_cur->y + ((v_prev->y - v_cur->y) * t);
                        out_count++;
                    }
                    if (out_flags[i] == 0) {
                        dst[out_count] = src[i];
                        out_count++;
                    }
                    prev_idx = (s16)i;
                }

                count = out_count;
                Render_SetClipSwapPtr(dst);
                Render_SetClipDstPtr(src);
                Render_SetClipSrcPtr(dst);
            }
            pass++;
        } while (pass < 2);

        Render_SetClipOutputPtr(Render_GetClipSrcPtr());
    }

    return (s32)count;
}

s32 HudText_FormatWrappedText(void * out_lines, void * in_text, s16 max_width) {
    RenderClipVertex *buf_a = Render_GetClipBufA();
    RenderClipVertex *src = Render_PtrAsClipVertex(in_text);
    RenderClipVertex *dst = Render_PtrAsClipVertex(out_lines);
    RenderClipVertex *clipped;
    s16 out_count;
    s32 i;

    for (i = 0; i < (s32)max_width; i++) {
        buf_a[i].x = src[i].x;
        buf_a[i].y = src[i].y;
        buf_a[i].z = src[i].z;
    }

    out_count = (s16)HudText_WrapAndMeasureLines(max_width);
    clipped = Render_GetClipOutputPtr();
    for (i = 0; i < (s32)out_count; i++) {
        dst[i].x = clipped[i].x;
        dst[i].y = clipped[i].y;
        dst[i].z = clipped[i].z;
    }
    return (s32)out_count;
}

s32 HudText_FormatCenteredText(void * out_lines, void * in_text, s16 max_width) {
    RenderClipVertex *buf_a = Render_GetClipBufA();
    RenderClipVertex *src = Render_PtrAsClipVertex(in_text);
    RenderClipVertex *dst = Render_PtrAsClipVertex(out_lines);
    RenderClipVertex *clipped;
    s16 out_count;
    s32 i;

    for (i = 0; i < (s32)max_width; i++) {
        buf_a[i].x = src[i].x;
        buf_a[i].y = src[i].y;
        buf_a[i].z = 1.0f / src[i].z;
    }

    out_count = (s16)HudText_MeasureLineWidth(max_width);
    clipped = Render_GetClipOutputPtr();
    for (i = 0; i < (s32)out_count; i++) {
        dst[i].x = clipped[i].x;
        dst[i].y = clipped[i].y;
        dst[i].z = 1.0f / clipped[i].z;
    }
    return (s32)out_count;
}

void HudText_SetLayoutBounds(f32 min_x, f32 min_y, f32 max_x, f32 max_y) {
    kConstFloat_Render_0750 = max_x;
    kConstFloat_Render_0754 = min_x;
    kConstFloat_Render_0758 = max_y;
    kConstFloat_Render_075C = min_y;
}
