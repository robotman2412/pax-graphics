// SPDX-License-Identifier: MIT
#include "sampling.h"

#include <string.h>

typedef struct {
    pax_rectf rect;
    float     sx, sy, tx, ty;
} rect_case_t;

static int check_rect(pax_buf_t *buf, rect_case_t c, enum draw_mode mode) {
    pax_rectf    r        = c.rect;
    capture_t    capture  = {.buf = buf};
    pax_shader_t shader   = capture_shader(&capture);
    bool         paletted = pax_buf_type_info(pax_buf_get_type(buf)).fmt_type == PAX_BUF_SUBTYPE_PALETTE;
    pax_col_t    ink      = paletted ? 1 : 0xffffffffu;
    pax_background(buf, 0);
    pax_reset_2d(buf, false);
    pax_apply_2d(buf, matrix_2d_translate(c.tx, c.ty));
    pax_apply_2d(buf, matrix_2d_scale(c.sx, c.sy));
    if (mode == SOLID) {
        pax_draw_rect(buf, ink, r.x, r.y, r.w, r.h);
    } else {
        pax_quadf swapped = {0, 0, 0, 1, 1, 1, 1, 0};
        pax_shade_rect(buf, ink, &shader, mode == SWAPPED ? &swapped : NULL, r.x, r.y, r.w, r.h);
    }
    pax_join();
    TEST_ASSERT(!capture.overflow);

    // Compare pixel centers directly against the two transformed corners.
    float x0 = r.x * c.sx + c.tx, x1 = (r.x + r.w) * c.sx + c.tx;
    float y0 = r.y * c.sy + c.ty, y1 = (r.y + r.h) * c.sy + c.ty;
    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            bool  inside = fminf(x0, x1) <= px && px < fmaxf(x0, x1) && fminf(y0, y1) <= py && py < fmaxf(y0, y1);
            // Keep UVs attached to the original corners even when clipped or mirrored.
            float s      = inside ? (px - x0) / (x1 - x0) : 0;
            float t      = inside ? (py - y0) / (y1 - y0) : 0;
            TEST_RETRHOW(check_sample(&capture, mode, x, y, inside, s, t));
        }
    }
    TEST_OK();
}

static int run_case(pax_buf_t *buf, rect_case_t c, enum draw_mode mode) {
    if (check_rect(buf, c, mode)) {
        test_failure_context(
            "%s rect (%g,%g,%g,%g) scale (%g,%g) translate (%g,%g)",
            mode == SOLID    ? "solid"
            : mode == SHADED ? "shaded"
                             : "swapped UV",
            c.rect.x,
            c.rect.y,
            c.rect.w,
            c.rect.h,
            c.sx,
            c.sy,
            c.tx,
            c.ty
        );
        return 1;
    }
    return 0;
}

static bool single_pixel;

static int sampling_test(pax_buf_t *buf) {
    pax_vec2i dims = pax_buf_get_dims(buf);
    if (dims.x < SIZE || dims.y < SIZE)
        TEST_SKIPPED();
    pax_clip(buf, 0, 0, SIZE, SIZE);
    static rect_case_t const small[] = {
        {{0, 0, 0.5f, 0.5f}, 1, 1, 0, 0},
        {{0.5f, 0.5f, 0.125f, 0.125f}, 1, 1, 0, 0},
        {{1, 1, -1, -1}, 1, 1, 0, 0},
    };
    static rect_case_t const cases[] = {
        // Rectangle, scale, translation.
        {{0.125f, 0.375f, 4, 3}, 1, 1, 0, 0},
        {{0, 0, 4, 3}, 1, 1, 0.375f, 0.125f},
        {{5, 1, -4, 3}, 1, 1, 0, 0},
        {{1, 4, 4, -3}, 1, 1, 0, 0},
        {{1, 1, 0, 3}, 1, 1, 0, 0},
        {{1, 1, 4, 0}, 1, 1, 0, 0},
        {{0.5f, 1.5f, 4, 3}, 1, 1, 0, 0},
        {{1, 1, 4, 3}, 1, 1, 0.375f, 0.625f},
        {{1, 1, 4, 3}, 1, 1, 0.625f, 0.375f},
        {{1, 2, 2, 5}, 2, 0.5f, 0.25f, 0.75f},
        {{1, 1, 3, 2}, -1.5f, 2, 6.75f, 0.25f},
        {{0, 0, 4, 3}, 1.5f, -2, -1.25f, 5.75f},
    };
    int status = 0;
    for (size_t i = 0; i < sizeof(small) / sizeof(*small); i++) {
        status |= run_case(buf, small[i], single_pixel ? SHADED : SOLID);
    }
    if (!single_pixel) {
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
            for (int mode = SOLID; mode <= SWAPPED; mode++) {
                status |= run_case(buf, cases[i], mode);
            }
        }
    }
    return status;
}

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "--single-pixel")) {
        single_pixel = true;
        argv++;
        argc--;
    }
    return test_wrapper(argc, argv, sampling_test);
}
