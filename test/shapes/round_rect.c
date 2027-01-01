#include "testcase.h"

static int round_rect_test(pax_buf_t *gfx) {
    pax_vec2i dims = pax_buf_get_dims(gfx);
    if (dims.x < 48 || dims.y < 32) {
        TEST_SKIPPED();
    }
    bool paletted = pax_buf_type_info(pax_buf_get_type(gfx)).fmt_type == PAX_BUF_SUBTYPE_PALETTE;
    pax_col_t color = paletted ? 1 : 0xffffffffu;
    for (int outline = 0; outline <= 1; outline++) {
        pax_background(gfx, 0);
        if (outline) {
            pax_outline_round_rect(gfx, color, 4, 4, 40, 24, 10);
        } else {
            pax_draw_round_rect(gfx, color, 4, 4, 40, 24, 10);
        }
        // Each diagonal crosses the arc about three pixels from the corner.
        for (int i = 0; i < 4; i++) {
            pax_recti area = {i & 1 ? 39 : 5, i & 2 ? 23 : 5, 5, 5};
            if (!test_ink_bounds(gfx, area, color).w) {
                TEST_FAIL("Missing corner %d (outline=%d)", i, outline);
            }
        }
    }

    pax_background(gfx, 0);
    pax_draw_round_rect4(gfx, color, 4, 4, 40, 24, 0, 6, 10, 2);
    pax_recti strip = test_ink_bounds(gfx, (pax_recti){4, 20, 30, 1}, color);
    if (strip.w != 30) {
        TEST_FAIL("Incomplete fill between unequal bottom corners");
    }
    return 0;
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, round_rect_test);
}
