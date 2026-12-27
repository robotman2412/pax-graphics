// SPDX-License-Identifier: MIT
#pragma once
#include "testcase.h"

#include <math.h>

enum { SIZE = 8 };

typedef struct {
    int   calls;
    float u, v;
} sample_t;

typedef struct {
    pax_buf_t *buf;
    sample_t   pixels[SIZE][SIZE];
    bool       overflow;
} capture_t;

static pax_col_t record_uv(pax_col_t tint, pax_col_t existing, int x, int y, float u, float v, void *args) {
    (void)existing;
    capture_t *capture = args;
    pax_vec2i  p       = pax_unorient_det_vec2i(capture->buf, (pax_vec2i){x, y});
    if ((unsigned)p.x >= SIZE || (unsigned)p.y >= SIZE) {
        capture->overflow = true;
    } else {
        sample_t *sample = &capture->pixels[p.y][p.x];
        sample->calls++;
        sample->u = u;
        sample->v = v;
    }
    return tint;
}

enum draw_mode { SOLID, SHADED, SWAPPED };

static pax_shader_t capture_shader(capture_t *capture) {
    pax_shader_t shader = {
        .schema_version    = 1,
        .schema_complement = (uint8_t)~1,
        .callback          = record_uv,
        .callback_args     = capture,
    };
    return shader;
}

static int check_sample(capture_t const *capture, enum draw_mode mode, int x, int y, bool inside, float s, float t) {
    TEST_EXPECT_BOOL(pax_get_pixel(capture->buf, x, y) == 0xffffffffu, inside, "pixel (%d,%d)", x, y);
    if (mode == SOLID)
        TEST_OK();
    sample_t sample = capture->pixels[y][x];
    TEST_EXPECT_INT(sample.calls, inside, "shader calls at (%d,%d)", x, y);
    if (!inside)
        TEST_OK();
    float u = mode == SWAPPED ? t : s, v = mode == SWAPPED ? s : t;
    TEST_ASSERT(
        fabsf(sample.u - u) < 1e-4f && fabsf(sample.v - v) < 1e-4f,
        "pixel (%d,%d) expected UV (%g,%g), got (%g,%g)",
        x,
        y,
        u,
        v,
        sample.u,
        sample.v
    );
    TEST_OK();
}
