/* Modular unit render/collision: Collision_TestSegmentTriangle, Collision_TestBoxPlaneMax, Collision_TestBoxPlaneMin and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

s32 Collision_TestSegmentTriangle(void * seg_start, void * seg_end, void * vtx_a, void * vtx_b, void * vtx_c) {
    Vec3f *a0 = Render_PtrAsVec3f(seg_start);
    Vec3f *a1 = Render_PtrAsVec3f(seg_end);
    Vec3f *b0 = Render_PtrAsVec3f(vtx_a);
    Vec3f *b1 = Render_PtrAsVec3f(vtx_b);
    Vec3f *hit_out = Render_PtrAsVec3f(vtx_c);

    f32 min_x = a1->x;
    f32 max_x;
    f32 dx_a = min_x - a0->x;
    f32 dx_b = b0->x - b1->x;
    f32 min_z;
    f32 max_z;
    f32 dz_a;
    f32 dz_b;
    f32 rel_x;
    f32 rel_z;
    f32 denom;
    f32 num_a;
    f32 num_b;
    s32 out_of_range;

    if (dx_a < 0.0f) {
        max_x = a0->x;
    } else {
        max_x = min_x;
        min_x = a0->x;
    }
    if (dx_b > 0.0f) {
        if ((max_x < b1->x) || (b0->x < min_x)) {
            return 0;
        }
    } else {
        if ((max_x < b0->x) || (b1->x < min_x)) {
            return 0;
        }
    }

    min_z = a1->z;
    dz_a = min_z - a0->z;
    dz_b = b0->z - b1->z;
    if (dz_a < 0.0f) {
        max_z = a0->z;
    } else {
        max_z = min_z;
        min_z = a0->z;
    }
    if (dz_b > 0.0f) {
        if ((max_z < b1->z) || (b0->z < min_z)) {
            return 0;
        }
    } else {
        if ((max_z < b0->z) || (b1->z < min_z)) {
            return 0;
        }
    }

    rel_x = a0->x - b0->x;
    rel_z = a0->z - b0->z;
    denom = (dz_a * dx_b) - (dx_a * dz_b);
    num_a = (dz_b * rel_x) - (dx_b * rel_z);

    if (denom > 0.0f) {
        out_of_range = ((num_a < 0.0f) || (denom < num_a)) ? 1 : 0;
    } else {
        out_of_range = ((num_a > 0.0f) || (num_a < denom)) ? 1 : 0;
    }
    if (out_of_range != 0) {
        return 0;
    }

    num_b = (dx_a * rel_z) - (dz_a * rel_x);
    if (denom > 0.0f) {
        out_of_range = ((num_b < 0.0f) || (denom < num_b)) ? 1 : 0;
    } else {
        out_of_range = ((num_b > 0.0f) || (num_b < denom)) ? 1 : 0;
    }
    if (out_of_range != 0) {
        return 0;
    }

    if ((denom <= 0.0002f) && (denom >= -0.0002f)) {
        return 1;
    }
    hit_out->x = a0->x + ((num_a * dx_a) / denom);
    hit_out->z = a0->z + ((num_a * dz_a) / denom);
    return 2;
}

s32 Collision_TestBoxPlaneMax(void * box_min, void * box_max, void * edge_dir, void * plane, f32 margin) {
    Vec3f *out = Render_PtrAsVec3f(box_min);
    Vec3f *origin = Render_PtrAsVec3f(box_max);
    Vec3f *dir = Render_PtrAsVec3f(edge_dir);
    RenderPlane4f *pl = Render_PtrAsPlane(plane);
    f32 nx = pl->nx;
    f32 dx = dir->x;
    f32 ny = pl->ny;
    f32 dy = dir->y;
    f32 nz = pl->nz;
    f32 dz = dir->z;
    f32 denom = (nx * dx) + (ny * dy) + (nz * dz);

    if (denom == 0.0f) {
        return 0;
    }

    {
        f32 ox = origin->x;
        f32 oy = origin->y;
        f32 oz = origin->z;
        f32 t = -((nx * ox) + (ny * oy) + (nz * oz) + pl->d) / denom;
        if (t < 0.0f) {
            t = 0.0f;
        }
        if (margin < t) {
            t = margin;
        }
        out->x = ox + (t * dx);
        out->y = oy + (t * dy);
        out->z = oz + (t * dz);
    }
    return 1;
}

s32 Collision_TestBoxPlaneMin(void * box_min, void * box_max, void * edge_dir, void * plane, f32 margin) {
    Vec3f *out = Render_PtrAsVec3f(box_min);
    Vec3f *origin = Render_PtrAsVec3f(box_max);
    Vec3f *dir = Render_PtrAsVec3f(edge_dir);
    RenderPlane4f *pl = Render_PtrAsPlane(plane);
    f32 nx = pl->nx;
    f32 dx = dir->x;
    f32 ny = pl->ny;
    f32 nz = pl->nz;
    f32 denom = (nx * dx) + (ny * dir->y) + (nz * dir->z);

    if (denom != 0.0f) {
        f32 ox = origin->x;
        f32 t = -((nx * ox) + (ny * origin->y) + (nz * origin->z) + pl->d) / denom;
        if ((t >= 0.0f) && (t <= margin)) {
            out->x = ox + (t * dx);
            out->y = origin->y + (t * dir->y);
            out->z = origin->z + (t * dir->z);
            return 1;
        }
    }
    return 0;
}

s32 Collision_TestSegmentSegment(void * box_a_min, void * box_a_max, void * seg_a_start, void * seg_a_dir, void * seg_b_start, void * seg_b_dir, f32 margin_a, f32 margin_b) {
    Vec3f cross_dir;
    RenderPlane4f plane_a;
    RenderPlane4f plane_b;

    Vec3_Cross(seg_a_dir, seg_b_dir, &cross_dir);
    Plane_FromEdgeAndAxis(&plane_a, &cross_dir, seg_a_dir, seg_a_start);
    Plane_FromEdgeAndAxis(&plane_b, &cross_dir, seg_b_dir, seg_b_start);
    if ((Collision_TestBoxPlaneMax(box_a_max, seg_b_start, seg_b_dir, &plane_a, margin_b) & 0xFF) != 0) {
        return (Collision_TestBoxPlaneMin(box_a_min, seg_a_start, seg_a_dir, &plane_b, margin_a) & 0xFF) != 0;
    }
    return 0;
}

void * Collision_StepRoomAndMesh(void * start_room, void * start_pos, void * end_pos, void * out_hit_pos) {
    RenderVisualComponent *room = Render_PtrAsVisual(start_room);
    Vec3f *seg_start = Render_PtrAsVec3f(start_pos);
    Vec3f *seg_end = Render_PtrAsVec3f(end_pos);
    Vec3f *hit_out = Render_PtrAsVec3f(out_hit_pos);
    RenderPortalLink *link;
    Vec3f seg_delta;
    Vec3f seg_dir;
    f32 seg_len;
    f32 hit_t;

    if (room == NULL) {
        return NULL;
    }

    link = room->ext->portal_links;
    seg_delta.x = seg_end->x - seg_start->x;
    seg_delta.y = seg_end->y - seg_start->y;
    seg_delta.z = seg_end->z - seg_start->z;
    seg_len = Vec3_Normalize(&seg_dir, &seg_delta);

    while (link != NULL) {
        RenderVisualComponent *door = link->door_visual;
        if ((Collision_TestBoundingSpheres(&door->sphere_center, seg_start, seg_len) & 0xFF) != 0) {
            RenderModelMeshDef *mesh = door->mesh_def;
            if (mesh != NULL) {
                Vec3f *vtx = mesh->vtx_positions;
                s32 tri_count = (s32)mesh->tri_count;
                s32 t;

                if ((mesh->flags_48 & 4U) != 0U) {
                    u16 *tri = Render_PtrAsU16(mesh->tri_indices);
                    for (t = 0; t < tri_count; t++, tri += 3) {
                        if (((Collision_IntersectSegmentTriangleNoCull(&seg_start->x, &seg_dir.x, &vtx[tri[0]], &vtx[tri[1]], &vtx[tri[2]], &hit_t) & 0xFF) != 0) &&
                            (hit_t >= 0.0f) &&
                            (hit_t <= seg_len)) {
                            if (hit_out != NULL) {
                                hit_out->x = (f32)((f64)(seg_start->x + (hit_t * seg_dir.x)) + ((f64)seg_dir.x * 0.1));
                                hit_out->y = (f32)((f64)(seg_start->y + (hit_t * seg_dir.y)) + ((f64)seg_dir.y * 0.1));
                                hit_out->z = (f32)((f64)(seg_start->z + (hit_t * seg_dir.z)) + ((f64)seg_dir.z * 0.1));
                            }
                            return link;
                        }
                    }
                } else {
                    u8 *tri = Render_PtrAsU8(mesh->tri_indices);
                    for (t = 0; t < tri_count; t++, tri += 3) {
                        if (((Collision_IntersectSegmentTriangleNoCull(&seg_start->x, &seg_dir.x, &vtx[tri[0]], &vtx[tri[1]], &vtx[tri[2]], &hit_t) & 0xFF) != 0) &&
                            (hit_t >= 0.0f) &&
                            (hit_t <= seg_len)) {
                            if (hit_out != NULL) {
                                hit_out->x = (f32)((f64)(seg_start->x + (hit_t * seg_dir.x)) + ((f64)seg_dir.x * 0.1));
                                hit_out->y = (f32)((f64)(seg_start->y + (hit_t * seg_dir.y)) + ((f64)seg_dir.y * 0.1));
                                hit_out->z = (f32)((f64)(seg_start->z + (hit_t * seg_dir.z)) + ((f64)seg_dir.z * 0.1));
                            }
                            return link;
                        }
                    }
                }
            }
        }
        link = link->next;
    }

    return NULL;
}
