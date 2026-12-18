/* Modular unit render/vec3_pair: Vec3Pair_Midpoint. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Vec3Pair_Midpoint(void * pair_a, void * pair_b, void * out_pair) {
    RenderMatrix3x3f *a = Render_PtrAsMatrix3x3f(pair_a);
    RenderMatrix3x3f *b = Render_PtrAsMatrix3x3f(pair_b);
    RenderMatrix3x3f *out = Render_PtrAsMatrix3x3f(out_pair);
    out->m[0][0] = (a->m[0][0] + b->m[0][0]) * 0.5f;
    out->m[0][1] = (a->m[0][1] + b->m[0][1]) * 0.5f;
    out->m[0][2] = (a->m[0][2] + b->m[0][2]) * 0.5f;
    out->m[1][0] = (a->m[1][0] + b->m[1][0]) * 0.5f;
    out->m[1][1] = (a->m[1][1] + b->m[1][1]) * 0.5f;
    out->m[1][2] = (a->m[1][2] + b->m[1][2]) * 0.5f;
    out->m[2][0] = (a->m[2][0] + b->m[2][0]) * 0.5f;
    out->m[2][1] = (a->m[2][1] + b->m[2][1]) * 0.5f;
    out->m[2][2] = (a->m[2][2] + b->m[2][2]) * 0.5f;
}
