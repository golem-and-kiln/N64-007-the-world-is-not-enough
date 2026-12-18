/* Modular unit overlays/ovl12_falling_out_ops: Ovl12_Mission_TickSkiPhysics and helpers. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"


void Ovl12_Mission_TickSkiPhysicsInternal(void * actor_ptr, void * walker_ptr, f32 target_speed, f32 steer_bias, s32 flags, u8 mode) {
    OvlLateActor * actor = Ovl_ActorFromVoid(actor_ptr);
    OvlTrackWalker * walker = Ovl_TrackWalker(walker_ptr);
    OvlTrackSegment * segs = Ovl_GetTrackSegments();
    OvlTrackLink * link;
    Vec3f cur_pos;
    Vec3f prev_step;
    Vec3f intersect_out;
    Vec3f quad_p0;
    Vec3f quad_p1;
    Vec3f h_left;
    Vec3f h_right;
    Vec3f mid_cur;
    Vec3f mid_next;
    Vec3f heading_vec;
    f32 rem_dist;
    f32 step_dx;
    f32 step_dz;
    f32 step_len;
    f32 sub_t;
    f32 cross;
    f32 tang_angle;
    f32 lean_val;
    f32 sum;
    f32 dy;
    f32 dy2;
    f32 turn_clamped;
    s32 is_player = (flags == 0);
    s32 target_yaw;
    s32 yaw_diff;
    s32 cam_diff;
    s32 loop_active;
    OvlClipEntryHeader * clip;

    if (gOvl12_AllocTrackTables_Flag == 0) {
        gOvl12_AllocTrackTables_Flag = 1;
        Ovl12_Mission_BuildSkiTrackGraph();
    }

    if (walker->track_idx < 0) {
        if (Ovl12_Mission_UpdateTrackPosition(actor, walker) == 0) {
            return;
        }
    }

    if ((flags == 0) || (flags == 3)) {
        if (actor->collision->flags_c & 8U) {
            if ((s16)walker->brake_frames >= 0x1F) {
                walker->speed *= 0.8f;
            }
            walker->brake_frames = 0U;
        } else {
            walker->brake_frames += 1U;
        }
    }

    cur_pos.x = actor->pos.x;
    cur_pos.y = 0.0f;
    cur_pos.z = actor->pos.z;

    walker->p0_x = segs[walker->node_tracks[1]].left_nodes[walker->node_segs[1]].pos.x;
    walker->p0_z = segs[walker->node_tracks[1]].left_nodes[walker->node_segs[1]].pos.z;
    walker->p2_x = segs[walker->node_tracks[1]].right_nodes[walker->node_segs[1]].pos.x;
    walker->p2_z = segs[walker->node_tracks[1]].right_nodes[walker->node_segs[1]].pos.z;
    walker->seg_t = 0.03125f;

    while (1) {
        Ovl12_EvalEdgeSplines(segs, walker, &h_left, &h_right);
        walker->p1_x = h_left.x;
        walker->p1_z = h_left.z;
        walker->p3_x = h_right.x;
        walker->p3_z = h_right.z;

        cross = ((cur_pos.z - h_left.z) * (h_right.x - h_left.x)) - ((cur_pos.x - h_left.x) * (h_right.z - h_left.z));
        if (cross > 0.0f) {
            break;
        }
        walker->p0_x = h_left.x;
        walker->p0_z = h_left.z;
        walker->p2_x = h_right.x;
        walker->p2_z = h_right.z;
        if ((walker->seg_t + 0.03125f) <= 1.0f) {
            walker->seg_t += 0.03125f;
        } else {
            break;
        }
    }

    if (walker->lane_pos < 0.0f) {
        Ovl12_Mission_IntersectLineSegments2D(&walker->p1_x, &walker->p3_x, &walker->p2_x, walker, &cur_pos, &intersect_out);
        if (intersect_out.x < 0.0f) {
            intersect_out.x = 0.0f;
        } else if (intersect_out.x > 1.0f) {
            intersect_out.x = 1.0f;
        }
        if (intersect_out.z < 0.0f) {
            intersect_out.z = 0.0f;
        } else if (intersect_out.z > 1.0f) {
            intersect_out.z = 1.0f;
        }
        sub_t = intersect_out.z;
        quad_p0.x = walker->p0_x + ((walker->p1_x - walker->p0_x) * sub_t);
        quad_p0.z = walker->p0_z + ((walker->p1_z - walker->p0_z) * sub_t);
        quad_p1.x = walker->p2_x + ((walker->p3_x - walker->p2_x) * sub_t);
        quad_p1.z = walker->p2_z + ((walker->p3_z - walker->p2_z) * sub_t);
        Ovl12_Mission_ProjectPointToSegment2D(&quad_p0, &quad_p1, &cur_pos, &cur_pos, 0.02f);
        Ovl12_Mission_IntersectLineSegments2D(&walker->p1_x, &walker->p3_x, &walker->p2_x, walker, &cur_pos, &intersect_out);
        if (intersect_out.x < 0.0f) {
            intersect_out.x = 0.0f;
        } else if (intersect_out.x > 1.0f) {
            intersect_out.x = 1.0f;
        }
        walker->lane_pos = intersect_out.x;
    }

    rem_dist = Math_Fabsf(target_speed);
    while (1) {
        if (target_speed >= 0.0f) {
            prev_step = cur_pos;
            cur_pos.x = walker->p1_x + ((walker->p3_x - walker->p1_x) * walker->lane_pos);
            cur_pos.z = walker->p1_z + ((walker->p3_z - walker->p1_z) * walker->lane_pos);
            quad_p0.x = walker->p1_x;
            quad_p0.z = walker->p1_z;
            quad_p1.x = walker->p3_x;
            quad_p1.z = walker->p3_z;
            Ovl12_Mission_ProjectPointToSegment2D(&quad_p0, &quad_p1, &cur_pos, &cur_pos, 0.02f);
            step_dx = cur_pos.x - prev_step.x;
            step_dz = cur_pos.z - prev_step.z;
            step_len = Math_SqrtfSafe((step_dx * step_dx) + (step_dz * step_dz));
            if ((rem_dist - step_len) <= 0.0f) {
                sub_t = rem_dist / step_len;
                prev_step.x += step_dx * sub_t;
                prev_step.z += step_dz * sub_t;
                break;
            }
            rem_dist -= step_len;
            walker->seg_t += 0.03125f;
            if (walker->seg_t > 1.0f) {
                s32 junction_taken = 0;

                walker->seg_t = 0.0f;
                walker->seg_idx = Ovl12_ClampTrackSeg(walker->seg_idx + 1, segs[walker->track_idx].left_count);
                walker->node_tracks[0] = (s16)walker->node_tracks[1];
                walker->node_segs[0] = (s16)walker->node_segs[1];
                link = (OvlTrackLink *)Ovl12_Mission_FindTrackNodeByCoord(walker);
                if (link != NULL) {
                    if (walker->seg_idx >= (segs[walker->track_idx].left_count - 2)) {
                        junction_taken = 1;
                    } else if (link->dst_seg < (segs[link->dst_track].left_count - 2)) {
                        f32 lx0 = segs[walker->node_tracks[1]].left_nodes[walker->node_segs[1]].pos.x;
                        f32 lz0 = segs[walker->node_tracks[1]].left_nodes[walker->node_segs[1]].pos.z;
                        f32 lx1 = segs[walker->node_tracks[2]].left_nodes[walker->node_segs[2]].pos.x;
                        f32 lz1 = segs[walker->node_tracks[2]].left_nodes[walker->node_segs[2]].pos.z;
                        f32 bx = segs[link->dst_track].left_nodes[link->dst_seg + 2].pos.x;
                        f32 bz = segs[link->dst_track].left_nodes[link->dst_seg + 2].pos.z;
                        f32 branch_cross = ((bz - lz0) * (lx1 - lx0)) - ((bx - lx0) * (lz1 - lz0));

                        if (branch_cross < 0.0f) {
                            if (walker->lane_pos <= 0.5f) {
                                junction_taken = 1;
                            }
                        } else if (walker->lane_pos >= 0.5f) {
                            junction_taken = 1;
                        }
                    } else {
                        junction_taken = 1;
                    }
                    if (junction_taken != 0) {
                        walker->prev_track_idx = walker->track_idx;
                        walker->prev_seg_idx = walker->seg_idx;
                        walker->track_idx = link->dst_track;
                        walker->seg_idx = link->dst_seg;
                    }
                }
                walker->node_tracks[1] = walker->track_idx;
                walker->node_segs[1] = Ovl12_ClampTrackSeg(walker->seg_idx, segs[walker->track_idx].left_count);
                walker->node_tracks[2] = walker->track_idx;
                walker->node_segs[2] = Ovl12_ClampTrackSeg(walker->seg_idx + 1, segs[walker->track_idx].left_count);
                walker->node_tracks[3] = walker->track_idx;
                walker->node_segs[3] = Ovl12_ClampTrackSeg(walker->seg_idx + 2, segs[walker->track_idx].left_count);
            }
            Ovl12_EvalEdgeSplines(segs, walker, &h_left, &h_right);
            walker->p0_x = walker->p1_x;
            walker->p0_z = walker->p1_z;
            walker->p2_x = walker->p3_x;
            walker->p2_z = walker->p3_z;
            walker->p1_x = h_left.x;
            walker->p1_z = h_left.z;
            walker->p3_x = h_right.x;
            walker->p3_z = h_right.z;
        } else {
            prev_step = cur_pos;
            cur_pos.x = walker->p0_x + ((walker->p2_x - walker->p0_x) * walker->lane_pos);
            cur_pos.z = walker->p0_z + ((walker->p2_z - walker->p0_z) * walker->lane_pos);
            quad_p0.x = walker->p0_x;
            quad_p0.z = walker->p0_z;
            quad_p1.x = walker->p2_x;
            quad_p1.z = walker->p2_z;
            Ovl12_Mission_ProjectPointToSegment2D(&quad_p0, &quad_p1, &cur_pos, &cur_pos, 0.02f);
            step_dx = cur_pos.x - prev_step.x;
            step_dz = cur_pos.z - prev_step.z;
            step_len = Math_SqrtfSafe((step_dx * step_dx) + (step_dz * step_dz));
            if ((rem_dist - step_len) <= 0.0f) {
                sub_t = rem_dist / step_len;
                prev_step.x += step_dx * sub_t;
                prev_step.z += step_dz * sub_t;
                break;
            }
            rem_dist -= step_len;
            walker->seg_t -= 0.03125f;
            if (walker->seg_t < 0.0f) {
                walker->seg_t = 1.0f;
                walker->seg_idx = Ovl12_ClampTrackSeg(walker->seg_idx - 1, segs[walker->track_idx].left_count);
                walker->node_tracks[3] = walker->node_tracks[2];
                walker->node_segs[3] = walker->node_segs[2];
                walker->node_tracks[2] = walker->node_tracks[1];
                walker->node_segs[2] = walker->node_segs[1];
                walker->node_tracks[1] = walker->track_idx;
                walker->node_segs[1] = walker->seg_idx;
                walker->node_tracks[0] = walker->track_idx;
                walker->node_segs[0] = Ovl12_ClampTrackSeg(walker->seg_idx - 1, segs[walker->track_idx].left_count);
            }
            Ovl12_EvalEdgeSplines(segs, walker, &h_left, &h_right);
            walker->p1_x = walker->p0_x;
            walker->p1_z = walker->p0_z;
            walker->p3_x = walker->p2_x;
            walker->p3_z = walker->p2_z;
            walker->p0_x = h_left.x;
            walker->p0_z = h_left.z;
            walker->p2_x = h_right.x;
            walker->p2_z = h_right.z;
        }
    }

    if ((flags == 0) || (flags < 0) || (flags >= 4)) {
        if ((s16)walker->brake_frames < 0x13) {
            if ((steer_bias <= 0.0002f) && (steer_bias >= -0.0002f)) {
                if (walker->lane_pos < 0.4f) {
                    steer_bias = -0.05f;
                } else if (walker->lane_pos > 0.6f) {
                    steer_bias = 0.05f;
                }
            }
            Ovl12_Mission_ToggleSkiBoostSound(actor, 1);
        } else {
            steer_bias = 0.0f;
            Ovl12_Mission_ToggleSkiBoostSound(actor, 0);
        }
    }

    if ((steer_bias > 0.0002f) || (steer_bias < -0.0002f)) {
        Ovl12_Mission_IntersectLineSegments2D(&walker->p1_x, &walker->p3_x, &walker->p2_x, walker, &prev_step, &intersect_out);
        sub_t = intersect_out.z;
        if (sub_t < 0.0f) {
            sub_t = 0.0f;
        } else if (sub_t > 1.0f) {
            sub_t = 1.0f;
        }
        quad_p0.x = walker->p0_x + ((walker->p1_x - walker->p0_x) * sub_t);
        quad_p0.z = walker->p0_z + ((walker->p1_z - walker->p0_z) * sub_t);
        quad_p1.x = walker->p2_x + ((walker->p3_x - walker->p2_x) * sub_t);
        quad_p1.z = walker->p2_z + ((walker->p3_z - walker->p2_z) * sub_t);
        tang_angle = (f32)(s32)(1024.0f - (Math_Atan2f(quad_p0.z - quad_p1.z, quad_p0.x - quad_p1.x) * 651.8986f));
        cur_pos.x = prev_step.x + (steer_bias * Math_CosBinaryAngle(tang_angle));
        cur_pos.z = prev_step.z + (steer_bias * Math_SinBinaryAngle(tang_angle));
        Ovl12_Mission_ProjectPointToSegment2D(&quad_p0, &quad_p1, &cur_pos, &cur_pos, 0.02f);
        Ovl12_Mission_IntersectLineSegments2D(&walker->p1_x, &walker->p3_x, &walker->p2_x, walker, &cur_pos, &intersect_out);
        if (intersect_out.x < 0.0f) {
            intersect_out.x = 0.0f;
        } else if (intersect_out.x > 1.0f) {
            intersect_out.x = 1.0f;
        }
        walker->lane_pos = intersect_out.x;
    } else {
        cur_pos.x = prev_step.x;
        cur_pos.z = prev_step.z;
    }

    actor->pos.x = cur_pos.x;
    actor->pos.z = cur_pos.z;
    mid_cur.x = walker->p1_x + ((walker->p3_x - walker->p1_x) * walker->lane_pos);
    mid_cur.z = walker->p1_z + ((walker->p3_z - walker->p1_z) * walker->lane_pos);
    walker->track_yaw = (f32)(s32)(1024.0f - (Math_Atan2Fast(mid_cur.x - actor->pos.x, mid_cur.z - actor->pos.z) * 651.8986f));

    if (flags == 1) {
        actor->rot.y = Math_Atan2Fast(actor->pos.x - actor->prev_pos.x, actor->pos.z - actor->prev_pos.z) * 651.8986f;
    } else if (flags == 2) {
        yaw_diff = Angle_Diff12Bit((s32)actor->rot.y, (s32)(walker->track_yaw + 2048.0f));
        actor->rot.y += (f32)yaw_diff * 0.1f;
    } else {
        mid_cur.x = (segs[walker->node_tracks[2]].left_nodes[walker->node_segs[2]].pos.x + segs[walker->node_tracks[3]].left_nodes[walker->node_segs[3]].pos.x) * 0.5f;
        mid_cur.z = (segs[walker->node_tracks[2]].left_nodes[walker->node_segs[2]].pos.z + segs[walker->node_tracks[3]].left_nodes[walker->node_segs[3]].pos.z) * 0.5f;
        mid_next.x = (segs[walker->node_tracks[2]].right_nodes[walker->node_segs[2]].pos.x + segs[walker->node_tracks[3]].right_nodes[walker->node_segs[3]].pos.x) * 0.5f;
        mid_next.z = (segs[walker->node_tracks[2]].right_nodes[walker->node_segs[2]].pos.z + segs[walker->node_tracks[3]].right_nodes[walker->node_segs[3]].pos.z) * 0.5f;
        mid_cur.x = (mid_cur.x + mid_next.x) * 0.5f;
        mid_cur.z = (mid_cur.z + mid_next.z) * 0.5f;
        target_yaw = (s32)(1024.0f - (Math_Atan2Fast(mid_cur.x - actor->pos.x, mid_cur.z - actor->pos.z) * 651.8986f));

        if (is_player != 0) {
            yaw_diff = ((target_yaw - gOvl12_TickSkiPhysicsInternal_State) << 20) >> 20;
            gOvl12_TickSkiPhysicsInternal_State += yaw_diff / 4;
            cam_diff = ((gOvl12_TickSkiPhysicsInternal_State - (s32)actor->rot.y) << 20) >> 20;
            actor->rot.y += (f32)(cam_diff / 8);
            cam_diff = (((s32)actor->rot.y - gOvl12_TickSkiPhysicsInternal_State) << 20) >> 20;
            if (cam_diff < -0x113) {
                actor->rot.y = (f32)(gOvl12_TickSkiPhysicsInternal_State - 0x113);
            } else if (cam_diff >= 0x114) {
                actor->rot.y = (f32)(gOvl12_TickSkiPhysicsInternal_State + 0x113);
            }
        } else if (mode != 0U) {
            cam_diff = ((target_yaw - (s32)actor->rot.y) << 20) >> 20;
            actor->rot.y += (f32)(cam_diff / 8);
        } else {
            actor->rot.y = walker->track_yaw;
        }

        heading_vec.x = Math_CosBinaryAngle(actor->rot.y);
        heading_vec.y = 0.0f;
        heading_vec.z = Math_SinBinaryAngle(actor->rot.y);
        lean_val = (1024.0f - (((heading_vec.x * walker->heading_dir.x) + (heading_vec.y * walker->heading_dir.y) + (heading_vec.z * walker->heading_dir.z)) * 651.8986f));
        sum = lean_val + walker->height_history[2] + walker->height_history[1] + walker->height_history[0];
        walker->height_history[2] = walker->height_history[1];
        walker->height_history[1] = walker->height_history[0];
        walker->height_history[0] = sum * 0.25f;

        dy = actor->pos.y - walker->height_history[0];
        dy2 = dy - walker->height_history[1];
        walker->height_history[0] = actor->pos.y;
        walker->height_history[1] = dy;

        loop_active = 1;
        while (loop_active != 0) {
            switch (walker->air_state) {
            case OVL_SKI_AIR_GROUNDED:
                if ((actor->collision->flags_c & 8U) == 0U) {
                    walker->air_state = OVL_SKI_AIR_FREEFALL;
                    loop_active = 0;
                } else if (dy2 > 0.06f) {
                    walker->air_state = OVL_SKI_AIR_ASCEND;
                } else {
                    if (walker->jump_anim_blend < 0.5f) {
                        walker->jump_anim_blend += 0.06f;
                        if (walker->jump_anim_blend > 0.5f) {
                            walker->jump_anim_blend = 0.5f;
                        }
                    } else if (walker->jump_anim_blend > 0.5f) {
                        walker->jump_anim_blend -= 0.06f;
                        if (walker->jump_anim_blend < 0.5f) {
                            walker->jump_anim_blend = 0.5f;
                        }
                    }
                    loop_active = 0;
                }
                break;

            case OVL_SKI_AIR_ASCEND:
                walker->jump_anim_blend -= 0.1f;
                if (walker->jump_anim_blend < 0.0f) {
                    walker->jump_anim_blend = 0.0f;
                    walker->air_state = OVL_SKI_AIR_GROUNDED;
                }
                loop_active = 0;
                break;

            case OVL_SKI_AIR_FREEFALL:
                if ((actor->collision->flags_c & 8U) == 0U) {
                    walker->jump_anim_blend += 0.1f;
                    loop_active = 0;
                } else if (walker->jump_anim_blend > 0.5f) {
                    walker->air_state = OVL_SKI_AIR_ASCEND;
                } else {
                    walker->air_state = OVL_SKI_AIR_GROUNDED;
                    loop_active = 0;
                }
                break;

            default:
                loop_active = 0;
                break;
            }
        }

        if (walker->jump_anim_blend < 0.0f) {
            walker->jump_anim_blend = 0.0f;
        } else if (walker->jump_anim_blend > 1.0f) {
            walker->jump_anim_blend = 1.0f;
        }

        yaw_diff = (((s32)walker->track_yaw - (s32)actor->rot.y) << 20) >> 20;
        sum = (f32)yaw_diff + walker->yaw_history[3] + walker->yaw_history[2] + walker->yaw_history[1] + walker->yaw_history[0];
        walker->yaw_history[3] = walker->yaw_history[2];
        walker->yaw_history[2] = walker->yaw_history[1];
        walker->yaw_history[1] = walker->yaw_history[0];
        walker->yaw_history[0] = sum * 0.2f;

        loop_active = 1;
        while (loop_active != 0) {
            switch (walker->anim_state) {
            case OVL_SKI_ANIM_CRUISE:
            default:
                if (mode != 0U) {
                    if ((Math_Fabsf((walker->yaw_history[0] < 4.0f) ? 1.0f : 0.0f) != 0.0f) && (actor->collision->flags_c & 8U) && (walker->height_history[1] < 0.0f)) {
                        walker->anim_state = OVL_SKI_ANIM_FLIP;
                        walker->flip_frame = 0;
                    } else {
                        turn_clamped = walker->yaw_history[0];
                        if (turn_clamped < -500.0f) {
                            turn_clamped = -500.0f;
                        } else if (turn_clamped > 500.0f) {
                            turn_clamped = 500.0f;
                        }
                        Anim_BlendActorTwoClips(actor, 0x25EU, 0x25DU, walker->jump_anim_blend, (turn_clamped + 500.0f) * 0.001f);
                        actor->collision->contact_flags |= 0x00400000U;
                        loop_active = 0;
                    }
                } else {
                    u32 rnd = TwineRandom_Next();

                    if (actor->collision->flags_c & 0x80U) {
                        Ovl_ActorResetAndStartClip(actor, (s32)((rnd & 1U) | 0x2B8U));
                        walker->anim_state = OVL_SKI_ANIM_CROUCH_TRANS;
                        walker->queued_anim_state = OVL_SKI_ANIM_RESET;
                    } else {
                        Ovl_ActorResetAndStartClip(actor, (s32)((rnd & 3U) | 0x2B4U));
                        walker->anim_state = OVL_SKI_ANIM_CROUCH_HOLD;
                        Ovl_SfxPlayIdAtWorldPos(&actor->pos, 0xC6U);
                    }
                }
                break;

            case OVL_SKI_ANIM_CROUCH_TRANS:
                if ((actor->collision->contact_flags & 0x10U) == 0U) {
                    loop_active = 0;
                } else {
                    walker->anim_state = walker->queued_anim_state;
                }
                break;

            case OVL_SKI_ANIM_CROUCH_HOLD:
                if (actor->collision->flags_c & 0x80U) {
                    walker->anim_state = OVL_SKI_ANIM_CRUISE;
                    Ovl_SfxPlayIdAtWorldPos(&actor->pos, 0xC7U);
                } else if (actor->collision->contact_flags & 0x10U) {
                    walker->anim_state = OVL_SKI_ANIM_CRUISE;
                } else {
                    loop_active = 0;
                }
                break;

            case OVL_SKI_ANIM_FLIP:
                clip = Ovl_LoadClipEntry(0x25F);
                Anim_BlendActorTwoClips(actor, 0x25FU, 0x260U, walker->jump_anim_blend, (f32)walker->flip_frame / (f32)(clip->frame_count - 1));
                actor->collision->contact_flags |= 0x00400000U;
                walker->flip_frame += 1;
                if (walker->flip_frame >= clip->frame_count) {
                    if (Math_Fabsf((walker->yaw_history[0] < 4.0f) ? 1.0f : 0.0f) != 0.0f) {
                        walker->flip_frame = 0;
                    } else {
                        walker->anim_state = OVL_SKI_ANIM_CRUISE;
                    }
                }
                loop_active = 0;
                break;

            case OVL_SKI_ANIM_RESET:
                walker->jump_anim_blend = 0.0f;
                walker->anim_state = OVL_SKI_ANIM_CRUISE;
                loop_active = 0;
                break;
            }
        }
    }

    if ((is_player != 0) && (walker->node_tracks[1] == 0) && (walker->node_segs[2] >= (segs[walker->node_tracks[2]].left_count - 1))) {
        Ovl_CutscenePlayIntroFromMenu(0x12);
    }
}

void Ovl12_Mission_TickSkiPhysics(void * actor, void * input, s32 flags, u8 mode) {
    Ovl12_Mission_TickSkiPhysicsInternal(actor, input, 0.0f, 0.0f, flags, mode);
}
