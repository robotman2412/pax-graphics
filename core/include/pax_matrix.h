
// SPDX-License-Identifier: MIT

#pragma once

#include "pax_config.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>

PAX_HEADER_BEGIN



/* Backwards compat typedefs. */
typedef struct struct_pax_1vec2f pax_vec1_t;
typedef struct struct_pax_2vec2f pax_vec2_t;
typedef struct struct_pax_3vec2f pax_vec3_t;
typedef struct struct_pax_4vec2f pax_vec4_t;
typedef struct struct_pax_2vec2f pax_line_t;
typedef struct struct_pax_3vec2f pax_tri_t;
typedef struct struct_pax_4vec2f pax_quad_t;
typedef struct struct_pax_rectf  pax_rect_t;

/* Integer vectors. */
typedef struct struct_pax_1vec2i pax_vec2i;
typedef struct struct_pax_1vec2i pax_1vec2i;
typedef struct struct_pax_recti  pax_recti;

/* Float vectors. */
typedef struct struct_pax_1vec2f pax_vec2f;
typedef struct struct_pax_1vec2f pax_1vec2f;
typedef struct struct_pax_2vec2f pax_2vec2f;
typedef struct struct_pax_3vec2f pax_3vec2f;
typedef struct struct_pax_4vec2f pax_4vec2f;
typedef struct struct_pax_2vec2f pax_linef;
typedef struct struct_pax_3vec2f pax_trif;
typedef struct struct_pax_4vec2f pax_quadf;
typedef struct struct_pax_rectf  pax_rectf;

#if CONFIG_PAX_COMPILE_MATRIX
typedef union matrix_2d        matrix_2d_t;
typedef struct matrix_stack_2d matrix_stack_2d_t;
#endif

struct struct_pax_1vec2i {
    // Single point.
    int x, y;
};

struct struct_pax_1vec2f {
    // Single point.
    float x, y;
};

struct struct_pax_2vec2f {
    // Line points.
    float x0, y0, x1, y1;
};

struct struct_pax_3vec2f {
    // Triangle points.
    float x0, y0, x1, y1, x2, y2;
};

struct struct_pax_4vec2f {
    // Quad points.
    float x0, y0, x1, y1, x2, y2, x3, y3;
};

struct struct_pax_recti {
    // Rectangle points.
    int x, y, w, h;
};

struct struct_pax_rectf {
    // Rectangle points.
    float x, y, w, h;
};

#if CONFIG_PAX_COMPILE_MATRIX
// Simplified representation of a 2D matrix.
// Excludes the bottom row, which is implicit.
// The matrix looks like this:
//   a0, a1, a2,
//   b0, b1, b2,
//   0,  0,  1
union matrix_2d {
    // Named members of the matrix.
    struct {
        float a0, a1, a2;
        float b0, b1, b2;
    };
    // Array members of the matrix.
    float arr[6];
};
#endif



#if CONFIG_PAX_COMPILE_MATRIX
// Check whether the matrix exactly equals the identity matrix.
static inline bool matrix_2d_is_identity(matrix_2d_t m) {
    return m.a0 == 1 && m.a1 == 0 && m.a2 == 0 && m.b0 == 0 && m.b1 == 1 && m.b2 == 0;
}
// Check whether the matrix represents no more than a translation.
static inline bool matrix_2d_is_identity1(matrix_2d_t m) {
    return m.a0 == 1 && m.a1 == 0 && m.b0 == 0 && m.b1 == 1;
}
// Check whether the matrix represents no more than a translation and/or scale.
static inline bool matrix_2d_is_identity2(matrix_2d_t m) {
    return m.a1 == 0 && m.b0 == 0;
}

// 2D identity matrix: represents no transformation.
static inline matrix_2d_t matrix_2d_identity() {
    return (matrix_2d_t){.arr = {1, 0, 0, 0, 1, 0}};
}
// 2D scale matrix: represents a 2D scaling.
static inline matrix_2d_t matrix_2d_scale(float x, float y) {
    return (matrix_2d_t){.arr = {x, 0, 0, 0, y, 0}};
}
// 2D translation matrix: represents a 2D movement of the camera.
static inline matrix_2d_t matrix_2d_translate(float x, float y) {
    return (matrix_2d_t){.arr = {1, 0, x, 0, 1, y}};
}
// 2D shear matrix: represents a 2D shearing.
static inline matrix_2d_t matrix_2d_shear(float x, float y) {
    return (matrix_2d_t){.arr = {1, y, 0, x, 1, 0}};
}
// 2D rotation matrix: represents a 2D rotation.
matrix_2d_t matrix_2d_rotate(float angle) __attribute__((const));

// 2D matrix: applies the transformation that b represents on to a.
matrix_2d_t matrix_2d_multiply(matrix_2d_t a, matrix_2d_t b) __attribute__((const));
// 2D matrix: applies the transformation that a represents on to a point.
void        matrix_2d_transform(matrix_2d_t a, float *x, float *y);
// 2D matrix: applies the transformation that a represents on to a point.
pax_vec2f   matrix_2d_transform_alt(matrix_2d_t a, pax_vec2f b) __attribute__((const));
#endif

// Convert the rectangle to one that covers the same area but with positive size.
pax_recti pax_recti_abs(pax_recti a) __attribute__((const));
// Convert the rectangle to one that covers the same area but with positive size.
pax_rectf pax_rectf_abs(pax_rectf a) __attribute__((const));
// Get the intersection between two rectangles.
// Returns {0, 0, 0, 0} if there is no intersection.
pax_recti pax_recti_intersect(pax_recti a, pax_recti b) __attribute__((const));
// Get the intersection between two rectangles.
// Returns {0, 0, 0, 0} if there is no intersection.
pax_rectf pax_rectf_intersect(pax_rectf a, pax_rectf b) __attribute__((const));

// 2D vector: unifies a given vector (it's magnitude will be 1).
// Does not work for vectors with all zero.
pax_vec2f pax_vec2f_unify(pax_vec2f vec);



PAX_HEADER_END
