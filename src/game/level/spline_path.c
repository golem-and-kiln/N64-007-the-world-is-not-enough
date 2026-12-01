/* Modular unit level/spline_path: SplinePath_EvaluateSegment. */

#include "game_api.h"
#include "level/stage_actors.h"

void *SplinePath_EvaluateSegment(f32 t, s32 control_count, void *control_points_ptr) {
    Vec3f *pts = (Vec3f *)control_points_ptr;
    Vec3f *out = StageActors_GetSplineEvalOutput();
    s32 max_seg = control_count - 3;
    f32 scaled;
    s32 seg_idx;
    f32 frac;

    if (max_seg <= 0) {
        return StageActors_GetSplineFallbackVec();
    }
    if (t < 0.0f) {
        scaled = 0.0f;
    } else if (t > 1.0f) {
        scaled = (f32)max_seg;
    } else {
        scaled = t * (f32)max_seg;
    }
    seg_idx = (s32)scaled;
    if (seg_idx >= max_seg) {
        seg_idx = max_seg;
    }
    frac = scaled - (f32)seg_idx;
    Spline_EvaluateHermite(&pts[seg_idx], &pts[seg_idx + 1], &pts[seg_idx + 2], &pts[seg_idx + 3], frac, out);
    return out;
}
