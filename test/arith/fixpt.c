// SPDX-License-Identifier: MIT

#include "arith/pax_fixpt.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>

// The long fixed-point implementation can fall back to 32 bits without int128.
_Static_assert(sizeof(fixpt_t) * CHAR_BIT == EXPECTED_BITS, "Unexpected fixpt_t width");
#if !CONFIG_PAX_USE_FIXED_POINT
_Static_assert(_Generic((fixpt_t)0, float: 1, default: 0), "Expected float");
#endif

static int failures;

#define CHECK(expr, expected)                                                                                          \
    do {                                                                                                               \
        double got = (expr), want = (expected);                                                                        \
        if (got != want) {                                                                                             \
            fprintf(stderr, "line %d: %s expected %g, got %g\n", __LINE__, #expr, want, got);                          \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static void arithmetic(void) {
    // All values and intermediate results here are exactly representable.
    fixpt_t a = fixpt_from_float(-1.75f);
    fixpt_t b = fixpt_from_int(2);
    CHECK(fixpt_to_int(a), -1);
    CHECK(fixpt_to_float(a), -1.75);
    CHECK(fixpt_to_float(b), 2);
    CHECK(fixpt_to_float(fixpt_neg(a)), 1.75);
    CHECK(fixpt_to_float(fixpt_add(a, b)), 0.25);
    CHECK(fixpt_to_float(fixpt_sub(a, b)), -3.75);
    CHECK(fixpt_to_float(fixpt_mul(a, b)), -3.5);
    CHECK(fixpt_to_float(fixpt_div(a, b)), -0.875);
    CHECK(fixpt_to_float(fixpt_madd(a, b, FIXPT_0p5)), -3);
    CHECK(fixpt_to_float(fixpt_sat_add(a, b)), 0.25);
    CHECK(fixpt_to_float(fixpt_sat_sub(a, b)), -3.75);
    CHECK(fixpt_to_float(fixpt_sat_mul(a, b)), -3.5);
    CHECK(fixpt_to_float(fixpt_sat_div(a, b)), -0.875);
    CHECK(fixpt_to_float(fixpt_sat_madd(a, b, FIXPT_0p5)), -3);
    CHECK(fixpt_to_float(fixpt_interp(a, b, FIXPT_0p5)), 0.125);
    CHECK(fixpt_to_float(fixpt_interp(a, b, b)), 5.75);
    CHECK(fixpt_to_float(fixpt_sat_interp(a, b, a)), -1.75);
    CHECK(fixpt_to_float(fixpt_sat_interp(a, b, b)), 2);
    CHECK(fixpt_to_float(fixpt_sat_interp(b, a, FIXPT_0p5)), 0.125);
    CHECK(fixpt_to_float(fixpt_int_mul(a, 3)), -5.25);
    CHECK(int_fixpt_mul(3, a), -5);
    CHECK(int_fixpt_mul_narrow(3, a), -5);
    CHECK(int_fixpt_mul_round(1, a), -2);
    CHECK(int_fixpt_mul_round_narrow(1, a), -2);
}

static void ordering_and_rounding(void) {
    for (int i = -8; i <= 8; i++) {
        int     previous = failures;
        float   x        = i * 0.25f;
        fixpt_t a        = FIXPT_F(x);
        CHECK(fixpt_to_float(fixpt_floor(a)), floorf(x));
        CHECK(fixpt_to_float(fixpt_ceil(a)), ceilf(x));
        CHECK(fixpt_to_float(fixpt_round(a)), roundf(x));
        CHECK(fixpt_lesser(a, FIXPT_0), x < 0);
        CHECK(fixpt_greater(a, FIXPT_0), x > 0);
        CHECK(fixpt_equal(a, FIXPT_0), x == 0);
        CHECK(fixpt_lesser_eq(a, FIXPT_0), x <= 0);
        CHECK(fixpt_greater_eq(a, FIXPT_0), x >= 0);
        CHECK(fixpt_to_float(fixpt_min(a, FIXPT_0)), fminf(x, 0));
        CHECK(fixpt_to_float(fixpt_max(a, FIXPT_0)), fmaxf(x, 0));
        if (failures != previous) {
            fprintf(stderr, "  input x = %g\n", x);
        }
    }
}

#if CONFIG_PAX_USE_FIXED_POINT
static void saturation(void) {
    // Compare raw values because float conversion loses low bits at the limits.
    fixpt_t hi = {FIXPT_RAW_MAX}, lo = {FIXPT_RAW_MIN};
    CHECK(fixpt_from_int(INT_MAX).raw == hi.raw, true);
    CHECK(fixpt_from_int(INT_MIN).raw == lo.raw, true);
    CHECK(fixpt_from_float(1e9f).raw == hi.raw, true);
    CHECK(fixpt_from_float(-1e9f).raw == lo.raw, true);
    CHECK(fixpt_neg(lo).raw == hi.raw, true);
    CHECK(fixpt_sat_add(hi, FIXPT_EPSILON).raw == hi.raw, true);
    CHECK(fixpt_sat_sub(lo, FIXPT_EPSILON).raw == lo.raw, true);
    CHECK(fixpt_sat_mul(hi, FIXPT_I(2)).raw == hi.raw, true);
    CHECK(fixpt_sat_madd(lo, FIXPT_1, FIXPT_I(-1)).raw == lo.raw, true);
    CHECK(fixpt_sat_div(lo, FIXPT_0p5).raw == lo.raw, true);
    CHECK(fixpt_div(FIXPT_1, FIXPT_I(3)).raw == FIXPT_FRAC_MUL / 3, true);
}
#endif

int main(void) {
    arithmetic();
    ordering_and_rounding();
#if CONFIG_PAX_USE_FIXED_POINT
    saturation();
#endif
    return failures != 0;
}
