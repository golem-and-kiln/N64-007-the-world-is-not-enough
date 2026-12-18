/* Modular unit render/plane: Plane_FromEdgeAndAxis. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Plane_FromEdgeAndAxis(void * out_plane, void * normal, void * edge_dir, void * origin) {
    RenderPlane4f *pl = Render_PtrAsPlane(out_plane);
    Vec3f *n = Render_PtrAsVec3f(normal);
    Vec3f *edge = Render_PtrAsVec3f(edge_dir);
    Vec3f *org = Render_PtrAsVec3f(origin);
    f32 nz = (n->x * edge->y) - (n->y * edge->x);

    pl->nx = (n->y * edge->z) - (n->z * edge->y);
    pl->ny = (n->z * edge->x) - (n->x * edge->z);
    pl->nz = nz;
    pl->d = ((-pl->nx * org->x) - (pl->ny * org->y)) - (nz * org->z);
}
