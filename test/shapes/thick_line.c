#include "testcase.h"

// Draw a thick line and the same shape using primitives that already honour the matrix and orientation, then
// compare where the ink ends up in logical coordinates.
static int compare_bounds(pax_recti line, pax_recti reference, char const *name) {
    if (line.x != reference.x || line.y != reference.y || line.w != reference.w || line.h != reference.h) {
        test_failure_message(__FILE_NAME__, __LINE__, "line == reference", "%s is drawn in the wrong place", name);
        test_failure_context("line: (%d, %d) size (%d, %d)", line.x, line.y, line.w, line.h);
        test_failure_context("reference: (%d, %d) size (%d, %d)", reference.x, reference.y, reference.w, reference.h);
        return 1;
    }
    if (line.w == 0) {
        TEST_FAIL("%s drew nothing", name);
    }
    return 0;
}

static int thick_line_test(pax_buf_t *gfx) {
    pax_vec2i const dims = pax_buf_get_dims(gfx);
    if (dims.x < 48 || dims.y < 48) {
        printf("Thick line test requires a framebuffer at least 48x48\n");
        TEST_SKIPPED();
    }

    bool const      paletted = pax_buf_type_info(pax_buf_get_type(gfx)).fmt_type == PAX_BUF_SUBTYPE_PALETTE;
    pax_col_t const color    = paletted ? 1 : 0xffffffffu;
    pax_col_t const mask     = paletted ? 1 : 0xffffffffu;
    pax_recti const area     = {0, 0, dims.x, dims.y};
    int             status   = 0;

    // Shapes are placed off-center so a missing orientation transform moves them.

    // Horizontal: same as a rectangle.
    pax_background(gfx, 0);
    pax_draw_thick_line(gfx, color, 4, 10, 40, 10, 4);
    pax_recti line = test_ink_bounds(gfx, area, mask);
    pax_background(gfx, 0);
    pax_draw_rect(gfx, color, 4, 8, 36, 4);
    status |= compare_bounds(line, test_ink_bounds(gfx, area, mask), "horizontal thick line");

    // Vertical: same as a rectangle.
    pax_background(gfx, 0);
    pax_draw_thick_line(gfx, color, 10, 4, 10, 30, 6);
    line = test_ink_bounds(gfx, area, mask);
    pax_background(gfx, 0);
    pax_draw_rect(gfx, color, 7, 4, 6, 26);
    status |= compare_bounds(line, test_ink_bounds(gfx, area, mask), "vertical thick line");

    // Diagonal: same as the two triangles making up its quad.
    float const x0 = 8, y0 = 40, x1 = 40, y1 = 8, half = 3;
    float const tx = half * 0.70710678f, ty = half * 0.70710678f;  // Unit tangent of (32, -32) is (0.707, 0.707)
    pax_background(gfx, 0);
    pax_draw_thick_line(gfx, color, x0, y0, x1, y1, 2 * half);
    line = test_ink_bounds(gfx, area, mask);
    pax_background(gfx, 0);
    pax_draw_tri(gfx, color, x0 + tx, y0 + ty, x1 + tx, y1 + ty, x1 - tx, y1 - ty);
    pax_draw_tri(gfx, color, x0 + tx, y0 + ty, x1 - tx, y1 - ty, x0 - tx, y0 - ty);
    status |= compare_bounds(line, test_ink_bounds(gfx, area, mask), "diagonal thick line");

    return status;
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, thick_line_test);
}
