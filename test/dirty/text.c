
#include "pax_gfx.h"
#include "testcase.h"

#include <math.h>

static char const text[] = "a0";

static int test_text_case(pax_buf_t *gfx, pax_col_t color, pax_font_t const *font, float mul) {
    pax_vec2f dim    = pax_draw_text(gfx, color, font, font->default_size * mul, 0, 0, text);
    pax_recti expect = {
        0,
        0,
        (int)ceilf(dim.x),
        (int)ceilf(dim.y),
    };
    expect = pax_recti_intersect(expect, pax_get_clip(gfx));
    TEST_EXPECT_RECTI(pax_get_dirty(gfx), expect);

    pax_background(gfx, 0);
    pax_mark_clean(gfx);

    TEST_OK();
}

#if CONFIG_PAX_COMPILE_MATRIX
static int test_affine_text(pax_buf_t *gfx, pax_col_t color) {
    pax_vec2i const dims = pax_buf_get_dims(gfx);
    if (dims.x < 64 || dims.y < 64) {
        TEST_OK();
    }

    pax_set_clip(gfx, ((pax_recti){4, 35, 39, 29}));
    pax_apply_2d(gfx, ((matrix_2d_t){.arr = {1.75f, 0.125f, -31, -0.375f, 0.5f, 30}}));
    pax_draw_text(gfx, color, pax_font_marker, pax_font_marker->default_size * 0.75f, 0, 51, text);

    pax_recti const ink = test_ink_bounds(gfx, (pax_recti){0, 0, dims.x, dims.y}, 0x00ffffffu);
    TEST_ASSERT(ink.w > 0 && ink.h > 0);
    pax_recti const physical_ink = pax_recti_abs(pax_orient_det_recti(gfx, ink));
    pax_recti const covered = pax_recti_intersect(physical_ink, pax_get_dirty(gfx));
    TEST_EXPECT_RECTI(covered, physical_ink);
    TEST_OK();
}
#endif

static int test_text(pax_buf_t *gfx) {
    pax_col_t col = pax_buf_type_info(pax_buf_get_type(gfx)).fmt_type == PAX_BUF_SUBTYPE_PALETTE ? 1 : 0xffffffff;

    pax_font_t const *const fonts[] = {
        pax_font_sky,
        pax_font_sky_mono,
        pax_font_saira_regular,
        pax_font_saira_condensed,
        pax_font_marker,
    };
    size_t const fonst_len = sizeof(fonts) / sizeof(*fonts);

    float const mul[] = {
        1.0f,
        2.0f,
        0.5f,
        1.5f,
    };
    size_t const mul_len = sizeof(mul) / sizeof(*mul);

    for (size_t x = 0; x < fonst_len; x++) {
        for (size_t y = 0; y < mul_len; y++) {
            TEST_RETRHOW(test_text_case(gfx, col, fonts[x], mul[y]));
        }
    }

#if CONFIG_PAX_COMPILE_MATRIX
    TEST_RETRHOW(test_affine_text(gfx, col));
#endif
    TEST_OK();
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, test_text);
}
