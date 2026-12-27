
// SPDX-License-Identifier: MIT

#ifndef PAX_FIXPT_H
#define PAX_FIXPT_H

#include "pax_config.h"

PAX_HEADER_BEGIN
#ifdef __cplusplus
extern "C" {
#endif



#if CONFIG_PAX_USE_FIXED_POINT

    #if CONFIG_PAX_USE_LONG_FIXED_POINT && defined(__SIZEOF_INT128__)
        #define FIXPT_INT_BITS   24
        #define FIXPT_FRAC_BITS  40
        #define FIXPT_FRAC_MUL   INT64_C(0x0000010000000000)
        #define FIXPT_FRAC_MUL_F 1099511627776.0F
        #define FIXPT_RAW_MAX    INT64_MAX
        #define FIXPT_RAW_MIN    INT64_MIN
typedef int64_t  fixpt_raw_t;
typedef __int128 fixpt_wide_t;
    #else
        #define FIXPT_INT_BITS   12
        #define FIXPT_FRAC_BITS  20
        #define FIXPT_FRAC_MUL   INT32_C(0x00100000)
        #define FIXPT_FRAC_MUL_F 1048576.0F
        #define FIXPT_RAW_MAX    INT32_MAX
        #define FIXPT_RAW_MIN    INT32_MIN
typedef int32_t fixpt_raw_t;
typedef int64_t fixpt_wide_t;
    #endif

typedef struct {
    fixpt_raw_t raw;
} fixpt_t;

    #define FIXPT_0       ((fixpt_t){0})
    #define FIXPT_1       ((fixpt_t){FIXPT_FRAC_MUL})
    #define FIXPT_0p5     ((fixpt_t){FIXPT_FRAC_MUL / 2})
    #define FIXPT_EPSILON ((fixpt_t){1})
    // Wrapping convert from integer.
    #define FIXPT_I(c)    ((fixpt_t){(fixpt_raw_t)(c) * FIXPT_FRAC_MUL})
    // Wrapping convert from float.
    #define FIXPT_F(c)    ((fixpt_t){(fixpt_raw_t)((c) * FIXPT_FRAC_MUL_F)})

// Saturating convert from integer.
static inline fixpt_t fixpt_from_int(int a) {
    if ((fixpt_raw_t)a > FIXPT_RAW_MAX / FIXPT_FRAC_MUL) {
        return (fixpt_t){FIXPT_RAW_MAX};
    } else if ((fixpt_raw_t)a < FIXPT_RAW_MIN / FIXPT_FRAC_MUL) {
        return (fixpt_t){FIXPT_RAW_MIN};
    } else {
        return FIXPT_I(a);
    }
}
// Saturating convert from float.
static inline fixpt_t fixpt_from_float(float a) {
    if (a > FIXPT_RAW_MAX / FIXPT_FRAC_MUL_F) {
        return (fixpt_t){FIXPT_RAW_MAX};
    } else if (a < FIXPT_RAW_MIN / FIXPT_FRAC_MUL_F) {
        return (fixpt_t){FIXPT_RAW_MIN};
    } else {
        return FIXPT_F(a);
    }
}

static inline fixpt_t fixpt_sat_interp(fixpt_t from, fixpt_t to, fixpt_t frac) {
    if (frac.raw < 0) {
        frac.raw = 0;
    } else if (frac.raw > FIXPT_FRAC_MUL) {
        frac.raw = FIXPT_FRAC_MUL;
    }
    fixpt_wide_t tmp = (fixpt_wide_t)(to.raw - from.raw) * (fixpt_wide_t)frac.raw;
    return (fixpt_t){from.raw + (fixpt_raw_t)(tmp / FIXPT_FRAC_MUL)};
}
static inline fixpt_t fixpt_sat_add(fixpt_t a, fixpt_t b) {
    if (a.raw > 0 && b.raw > FIXPT_RAW_MAX - a.raw) {
        return (fixpt_t){FIXPT_RAW_MAX};
    } else if (a.raw < 0 && b.raw < FIXPT_RAW_MIN - a.raw) {
        return (fixpt_t){FIXPT_RAW_MIN};
    } else {
        return (fixpt_t){a.raw + b.raw};
    }
}
static inline fixpt_t fixpt_sat_sub(fixpt_t a, fixpt_t b) {
    return fixpt_sat_add(a, (fixpt_t){-b.raw});
}
static inline fixpt_t fixpt_sat_mul(fixpt_t a, fixpt_t b) {
    fixpt_wide_t tmp = ((fixpt_wide_t)a.raw * (fixpt_wide_t)b.raw + FIXPT_FRAC_MUL / 2) >> FIXPT_FRAC_BITS;
    if (tmp > FIXPT_RAW_MAX) {
        return (fixpt_t){FIXPT_RAW_MAX};
    } else if (tmp < FIXPT_RAW_MIN) {
        return (fixpt_t){FIXPT_RAW_MIN};
    } else {
        return (fixpt_t){(fixpt_raw_t)tmp};
    }
}
static inline fixpt_t fixpt_sat_madd(fixpt_t mul_a, fixpt_t mul_b, fixpt_t add) {
    fixpt_wide_t tmp  = ((fixpt_wide_t)mul_a.raw * (fixpt_wide_t)mul_b.raw + FIXPT_FRAC_MUL / 2) >> FIXPT_FRAC_BITS;
    tmp              += (fixpt_wide_t)add.raw;
    if (tmp > FIXPT_RAW_MAX) {
        return (fixpt_t){FIXPT_RAW_MAX};
    } else if (tmp < FIXPT_RAW_MIN) {
        return (fixpt_t){FIXPT_RAW_MIN};
    } else {
        return (fixpt_t){(fixpt_raw_t)tmp};
    }
}
static inline fixpt_t fixpt_sat_div(fixpt_t lhs, fixpt_t rhs) {
    fixpt_wide_t tmp = (fixpt_wide_t)lhs.raw * FIXPT_FRAC_MUL / (fixpt_wide_t)rhs.raw;
    if (tmp > FIXPT_RAW_MAX) {
        return (fixpt_t){FIXPT_RAW_MAX};
    } else if (tmp < FIXPT_RAW_MIN) {
        return (fixpt_t){FIXPT_RAW_MIN};
    } else {
        return (fixpt_t){(fixpt_raw_t)tmp};
    }
}

static inline fixpt_t fixpt_interp(fixpt_t from, fixpt_t to, fixpt_t frac) {
    fixpt_wide_t tmp = (fixpt_wide_t)(to.raw - from.raw) * (fixpt_wide_t)frac.raw;
    return (fixpt_t){from.raw + (fixpt_raw_t)(tmp / FIXPT_FRAC_MUL)};
}
static inline fixpt_t fixpt_neg(fixpt_t a) {
    if (a.raw == FIXPT_RAW_MIN) {
        return (fixpt_t){FIXPT_RAW_MAX};
    }
    return (fixpt_t){-a.raw};
}
static inline fixpt_t fixpt_add(fixpt_t a, fixpt_t b) {
    return (fixpt_t){a.raw + b.raw};
}
static inline fixpt_t fixpt_sub(fixpt_t a, fixpt_t b) {
    return fixpt_add(a, (fixpt_t){-b.raw});
}
static inline fixpt_t fixpt_mul(fixpt_t a, fixpt_t b) {
    fixpt_wide_t tmp = ((fixpt_wide_t)a.raw * (fixpt_wide_t)b.raw + FIXPT_FRAC_MUL / 2) >> FIXPT_FRAC_BITS;
    return (fixpt_t){(fixpt_raw_t)tmp};
}
static inline fixpt_t fixpt_madd(fixpt_t mul_a, fixpt_t mul_b, fixpt_t add) {
    fixpt_wide_t tmp  = ((fixpt_wide_t)mul_a.raw * (fixpt_wide_t)mul_b.raw + FIXPT_FRAC_MUL / 2) >> FIXPT_FRAC_BITS;
    tmp              += (fixpt_wide_t)add.raw;
    return (fixpt_t){(fixpt_raw_t)tmp};
}
static inline fixpt_t fixpt_div(fixpt_t lhs, fixpt_t rhs) {
    fixpt_wide_t tmp = (fixpt_wide_t)lhs.raw * FIXPT_FRAC_MUL / (fixpt_wide_t)rhs.raw;
    return (fixpt_t){(fixpt_raw_t)tmp};
}

static inline bool fixpt_lesser(fixpt_t lhs, fixpt_t rhs) {
    return lhs.raw < rhs.raw;
}
static inline bool fixpt_greater(fixpt_t lhs, fixpt_t rhs) {
    return lhs.raw > rhs.raw;
}
static inline bool fixpt_lesser_eq(fixpt_t lhs, fixpt_t rhs) {
    return lhs.raw <= rhs.raw;
}
static inline bool fixpt_greater_eq(fixpt_t lhs, fixpt_t rhs) {
    return lhs.raw >= rhs.raw;
}
static inline bool fixpt_equal(fixpt_t lhs, fixpt_t rhs) {
    return lhs.raw == rhs.raw;
}

static inline fixpt_t fixpt_round(fixpt_t a) {
    fixpt_raw_t intg  = a.raw / FIXPT_FRAC_MUL * FIXPT_FRAC_MUL;
    fixpt_raw_t frac  = a.raw - intg;
    intg             += frac / (FIXPT_FRAC_MUL / 2) * FIXPT_FRAC_MUL;
    return (fixpt_t){intg};
}
static inline fixpt_t fixpt_ceil(fixpt_t a) {
    return (fixpt_t){-(-a.raw >> FIXPT_FRAC_BITS << FIXPT_FRAC_BITS)};
}
static inline fixpt_t fixpt_floor(fixpt_t a) {
    return (fixpt_t){a.raw >> FIXPT_FRAC_BITS << FIXPT_FRAC_BITS};
}
static inline fixpt_t fixpt_min(fixpt_t a, fixpt_t b) {
    return (a.raw < b.raw) ? a : b;
}
static inline fixpt_t fixpt_max(fixpt_t a, fixpt_t b) {
    return (a.raw > b.raw) ? a : b;
}

static inline fixpt_t fixpt_int_mul(fixpt_t a, int b) {
    return (fixpt_t){a.raw * (fixpt_raw_t)b};
}

static inline int int_fixpt_mul(int a, fixpt_t b) {
    return (int)((fixpt_wide_t)a * (fixpt_wide_t)b.raw / FIXPT_FRAC_MUL);
}
static inline int int_fixpt_mul_round(int a, fixpt_t b) {
    return (int)(((fixpt_wide_t)a * (fixpt_wide_t)b.raw + FIXPT_FRAC_MUL / 2) >> FIXPT_FRAC_BITS);
}
// Narrow multiply (assumes that the product is no wider than FIXPT_INT_BITS).
static inline int int_fixpt_mul_narrow(int a, fixpt_t b) {
    return (fixpt_raw_t)a * b.raw / FIXPT_FRAC_MUL;
}
// Narrow multiply (assumes that the product is no wider than FIXPT_INT_BITS).
static inline int int_fixpt_mul_round_narrow(int a, fixpt_t b) {
    return ((fixpt_raw_t)a * b.raw + FIXPT_FRAC_MUL / 2) >> FIXPT_FRAC_BITS;
}

static inline int fixpt_to_int(fixpt_t c) {
    return c.raw / FIXPT_FRAC_MUL;
}
static inline float fixpt_to_float(fixpt_t c) {
    return (float)c.raw / FIXPT_FRAC_MUL_F;
}



#else // Use float.

    #include <math.h>

typedef float fixpt_t;

static inline fixpt_t fixpt_from_int(int a) {
    return (float)a;
}
static inline fixpt_t fixpt_from_float(float a) {
    return a;
}

    #define FIXPT_0       (0.0F)
    #define FIXPT_1       (1.0F)
    #define FIXPT_0p5     (0.5F)
    #define FIXPT_EPSILON (0x1.0P-20F)
    #define FIXPT_I(c)    ((fixpt_t)(c))
    #define FIXPT_F(c)    ((fixpt_t)(c))

static inline fixpt_t fixpt_sat_interp(fixpt_t from, fixpt_t to, fixpt_t frac) {
    if (frac < 0) {
        frac = 0;
    } else if (frac > 1) {
        frac = 1;
    }
    return from + (to - from) * frac;
}
static inline fixpt_t fixpt_sat_add(fixpt_t a, fixpt_t b) {
    return a + b;
}
static inline fixpt_t fixpt_sat_sub(fixpt_t a, fixpt_t b) {
    return a - b;
}
static inline fixpt_t fixpt_sat_mul(fixpt_t a, fixpt_t b) {
    return a * b;
}
static inline fixpt_t fixpt_sat_madd(fixpt_t mul_a, fixpt_t mul_b, fixpt_t add) {
    return mul_a * mul_b + add;
}
static inline fixpt_t fixpt_sat_div(fixpt_t lhs, fixpt_t rhs) {
    return lhs / rhs;
}

static inline fixpt_t fixpt_interp(fixpt_t from, fixpt_t to, fixpt_t frac) {
    return from + (to - from) * frac;
}
static inline fixpt_t fixpt_neg(fixpt_t a) {
    return -a;
}
static inline fixpt_t fixpt_add(fixpt_t a, fixpt_t b) {
    return a + b;
}
static inline fixpt_t fixpt_sub(fixpt_t a, fixpt_t b) {
    return a - b;
}
static inline fixpt_t fixpt_mul(fixpt_t a, fixpt_t b) {
    return a * b;
}
static inline fixpt_t fixpt_madd(fixpt_t mul_a, fixpt_t mul_b, fixpt_t add) {
    return mul_a * mul_b + add;
}
static inline fixpt_t fixpt_div(fixpt_t lhs, fixpt_t rhs) {
    return lhs / rhs;
}

static inline bool fixpt_lesser(fixpt_t lhs, fixpt_t rhs) {
    return lhs < rhs;
}
static inline bool fixpt_greater(fixpt_t lhs, fixpt_t rhs) {
    return lhs > rhs;
}
static inline bool fixpt_lesser_eq(fixpt_t lhs, fixpt_t rhs) {
    return lhs <= rhs;
}
static inline bool fixpt_greater_eq(fixpt_t lhs, fixpt_t rhs) {
    return lhs >= rhs;
}
static inline bool fixpt_equal(fixpt_t lhs, fixpt_t rhs) {
    return lhs == rhs;
}

static inline fixpt_t fixpt_round(fixpt_t a) {
    return roundf(a);
}
static inline fixpt_t fixpt_ceil(fixpt_t a) {
    return ceilf(a);
}
static inline fixpt_t fixpt_floor(fixpt_t a) {
    return floorf(a);
}
static inline fixpt_t fixpt_min(fixpt_t a, fixpt_t b) {
    return fminf(a, b);
}
static inline fixpt_t fixpt_max(fixpt_t a, fixpt_t b) {
    return fmaxf(a, b);
}

static inline fixpt_t fixpt_int_mul(fixpt_t a, int b) {
    return a * (float)b;
}

static inline int int_fixpt_mul(int a, fixpt_t b) {
    return (int)((float)a * b);
}
static inline int int_fixpt_mul_round(int a, fixpt_t b) {
    return (int)roundf((float)a * b);
}
// Narrow multiply (assumes that the product is no wider than FIXPT_INT_BITS).
static inline int int_fixpt_mul_narrow(int a, fixpt_t b) {
    return (int)((float)a * b);
}
// Narrow multiply (assumes that the product is no wider than FIXPT_INT_BITS).
static inline int int_fixpt_mul_round_narrow(int a, fixpt_t b) {
    return (int)roundf((float)a * b);
}

static inline int fixpt_to_int(fixpt_t c) {
    return (int)c;
}
static inline float fixpt_to_float(fixpt_t c) {
    return (float)c;
}

#endif



#ifdef __cplusplus
}
#endif
PAX_HEADER_END

#endif // PAX_FIXPT_H
