/* Modular unit mission/actor_paths: Path_EvaluateSplinePoint, Path_AdvanceEntityAlongSpline. */

#include "game_api.h"
#include "mission/mission_and_effects.h"

void Path_EvaluateSplinePoint(void *spline_data, s32 closed_loop, f32 progress) {
    SplineData *spline = spline_data;
    Vec3f ray_origin;
    Vec3f hit_pos;
    Vec3f hit_normal;
    s32 i;

    if ((closed_loop & 0xFF) != 0) {
        for (i = 0; i < spline->point_count; i++) {
            MissionRoomNode *room;

            ray_origin = spline->points[i].pos;
            room = WorldRoom_FindContainingPoint(&ray_origin.x);
            if ((room != NULL) &&
                ((Collision_RaycastWorldAndActors(room, &ray_origin.x, &hit_pos, &hit_normal, 50.0f, 0, 0, 0) & 0xFF) != 0)) {
                spline->points[i].pos.y = hit_pos.y + progress;
            }
        }
    }

    for (i = 0; i < spline->point_count; i++) {
        spline->points[i].rot.x *= 0.0027777778f;
        spline->points[i].rot.y *= 0.0027777778f;
        spline->points[i].rot.z *= 0.0027777778f;
    }

    for (i = 0; i < spline->point_count - 1; i++) {
        f32 dx = (f32)Angle_Diff12Bit((s32)spline->points[i].rot.x, (s32)spline->points[i + 1].rot.x);
        f32 dy = (f32)Angle_Diff12Bit((s32)spline->points[i].rot.y, (s32)spline->points[i + 1].rot.y);
        f32 dz = (f32)Angle_Diff12Bit((s32)spline->points[i].rot.z, (s32)spline->points[i + 1].rot.z);

        spline->points[i + 1].rot.x = spline->points[i].rot.x + dx;
        spline->points[i + 1].rot.y = spline->points[i].rot.y + dy;
        spline->points[i + 1].rot.z = spline->points[i].rot.z + dz;
    }
}

void Path_AdvanceEntityAlongSpline(void *entity, void *spline_state) {
    MissionActor *actor = entity;
    SplineData *spline = spline_state;
    SplineControlPoint *pts;
    Vec3f interp_rot;
    s16 seg;
    s32 idx0;
    s32 idx1;
    s32 idx2;
    s32 idx3;

    if (spline->progress > 1.0f) {
        spline->segment_index += 1;
        spline->progress -= 1.0f;
    }

    seg = (s16)spline->segment_index;
    pts = spline->points;
    idx0 = (seg - 1 >= 0) ? (seg - 1) : 0;
    idx1 = (seg >= 0) ? seg : 0;
    idx2 = (seg + 1 >= 0) ? (seg + 1) : 0;
    idx3 = (seg + 2 >= 0) ? (seg + 2) : 0;

    Spline_EvaluateHermite(&pts[idx0].pos, &pts[idx1].pos, &pts[idx2].pos, &pts[idx3].pos, spline->progress, &actor->pos);
    Spline_EvaluateHermite(&pts[idx0].rot, &pts[idx1].rot, &pts[idx2].rot, &pts[idx3].rot, spline->progress, &interp_rot);
    actor->move_speed = interp_rot.x;
    actor->yaw = interp_rot.y;
    actor->pitch = interp_rot.z;
}
