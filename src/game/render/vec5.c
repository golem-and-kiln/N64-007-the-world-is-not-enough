/* Modular unit render/vec5: Vec5_TriangleCentroid. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Vec5_TriangleCentroid(void * vtx_a, void * vtx_b, void * vtx_c, void * out_centroid) {
    RenderVec5f *a = Render_PtrAsVec5f(vtx_a);
    RenderVec5f *b = Render_PtrAsVec5f(vtx_b);
    RenderVec5f *c = Render_PtrAsVec5f(vtx_c);
    RenderVec5f *out = Render_PtrAsVec5f(out_centroid);
    out->x = (a->x + b->x + c->x) * 0.33333334f;
    out->y = (a->y + b->y + c->y) * 0.33333334f;
    out->z = (a->z + b->z + c->z) * 0.33333334f;
    out->u = (a->u + b->u + c->u) * 0.33333334f;
    out->v = (a->v + b->v + c->v) * 0.33333334f;
}
