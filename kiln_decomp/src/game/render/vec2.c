/* Modular unit render/vec2: Vec2_Scale, Vec2_LengthApprox. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Vec2_Scale(void * vec, f32 scale_x, f32 scale_y) {
    RenderVec2f *v = Render_PtrAsVec2f(vec);
    v->x *= scale_x;
    v->y *= scale_y;
}

f32 Vec2_LengthApprox(f32 x, f32 y) {
    f32 ax = Math_Fabsf(x);
    f32 ay = Math_Fabsf(y);
    f32 major;
    f32 minor;

    if (ay < ax) {
        major = ax;
        minor = ay;
    } else {
        major = ay;
        minor = ax;
    }
    return (major * 0.9604f) + (minor * 0.3978f);
}
