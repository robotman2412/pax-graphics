#include "testcase.h"

static int check_primitive(pax_buf_t const *gfx, pax_recti clip, char const *name) {
    int const status = test_clip_spillage(gfx, clip);
    if (status) {
        test_failure_context("primitive: %s", name);
        return status;
    }

    for (int y = clip.y; y < clip.y + clip.h; y++) {
        for (int x = clip.x; x < clip.x + clip.w; x++) {
            if (pax_get_pixel(gfx, x, y) == 0xffffffffu) {
                TEST_OK();
            }
        }
    }
    TEST_FAIL("%s drew no white pixels inside the clip", name);
}

static int prim_overdraw_test(pax_buf_t *gfx) {
    pax_vec2i const dims = pax_buf_get_dims(gfx);
    if (dims.x < 7 || dims.y < 7) {
        printf("Primitive overdraw requires a framebuffer at least 7x7\n");
        TEST_SKIPPED();
    }

    bool const paletted = pax_buf_type_info(pax_buf_get_type(gfx)).fmt_type == PAX_BUF_SUBTYPE_PALETTE;
    pax_col_t const color = paletted ? 1 : 0xffffffffu;
    int const x = dims.x / 2;
    int const y = dims.y / 2;
    pax_recti const clip = {x - 1, y - 1, 3, 3};
    pax_set_clip(gfx, clip);

    pax_draw_tri(gfx, color, x - 3, y - 3, x + 3, y - 3, x, y + 3);
    int status = check_primitive(gfx, clip, "triangle");

    pax_background(gfx, 0);
    pax_draw_line(gfx, color, x - 3, y, x + 3, y);
    status |= check_primitive(gfx, clip, "horizontal line");

    pax_background(gfx, 0);
    pax_draw_line(gfx, color, x, y - 3, x, y + 3);
    status |= check_primitive(gfx, clip, "vertical line");

    pax_background(gfx, 0);
    pax_draw_line(gfx, color, x - 3, y - 3, x + 3, y + 3);
    status |= check_primitive(gfx, clip, "diagonal line");

    pax_background(gfx, 0);
    pax_draw_rect(gfx, color, x - 3, y - 3, 6, 6);
    status |= check_primitive(gfx, clip, "rectangle");

    return status;
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, prim_overdraw_test);
}
