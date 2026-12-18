/* Modular unit input/math: Math_PowSafe. */

#include "game_api.h"
#include "input/controller_and_save.h"

f32 Math_PowSafe(f64 base, f64 exponent) {
    f64 abs_base = base;
    f64 result = abs_base;
    s32 sign = 1;
    s32 is_base_one = (abs_base == kConstFloat_Input_2180) ? 1 : 0;
    s32 is_exp_one = (exponent == kConstFloat_Input_2180) ? 1 : 0;

    if ((is_base_one | is_exp_one) == 0) {
        result = 0.0;
        if (abs_base != 0.0) {
            if (abs_base < 0.0) {
                s32 exp_int = (s32)exponent;

                if (exponent == (f64)exp_int) {
                    if ((exp_int & 1) != 0) {
                        sign = -1;
                    }
                    abs_base = Input_Fabsd(abs_base);
                    result = exp(log(abs_base) * exponent) * (f64)sign;
                }
            } else {
                result = exp(log(abs_base) * exponent) * (f64)sign;
            }
        }
    }
    return (f32)result;
}
