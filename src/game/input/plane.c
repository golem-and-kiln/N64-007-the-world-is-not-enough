/* Modular unit input/plane: Plane_SignedDistance. */

#include "game_api.h"
#include "input/controller_and_save.h"

f32 Plane_SignedDistance(f32 *point, void *plane) {
    InputPlane4f *p = plane;

    return (p->a * point[0]) + (p->b * point[1]) + (p->c * point[2]) + p->d;
}
