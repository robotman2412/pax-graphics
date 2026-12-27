// SPDX-License-Identifier: MIT

#include "pax_renderer.h"
#include "sampling.h"

typedef struct {
    char const *name;
    pax_rectf   rect;
    matrix_2d_t matrix;
} transform_case_t;

static pax_quadf quad(pax_vec2f const p[4]) {
    return (pax_quadf){p[0].x, p[0].y, p[1].x, p[1].y, p[2].x, p[2].y, p[3].x, p[3].y};
}

// Intersect the horizontal line through the pixel center with each polygon edge.
// Include the upper endpoint only, so a shared vertex counts once.
static bool contains(pax_vec2f const p[4], float x, float y) {
    bool inside = false;
    for (int i = 0; i < 4; i++) {
        pax_vec2f a = p[i], b = p[(i + 1) % 4];
        if ((a.y <= y) != (b.y <= y)) {
            float edge = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y);
            if (x < edge)
                inside = !inside;
        }
    }
    return inside;
}

// Interpolate along the two edges crossing the physical scanline, then across
// the span. Clipping must not move the original UV endpoints.
static pax_vec2f mix(pax_vec2f a, pax_vec2f b, float t) {
    return (pax_vec2f){a.x + t * (b.x - a.x), a.y + t * (b.y - a.y)};
}

static pax_vec2f scanline_uv(pax_vec2f const p[4], pax_vec2f const uv[4], pax_vec2f sample) {
    float     x[2];
    pax_vec2f ends[2];
    int       n = 0;
    for (int i = 0; i < 4; i++) {
        int j = (i + 1) % 4;
        if ((p[i].y <= sample.y) == (p[j].y <= sample.y))
            continue;
        float t   = (sample.y - p[i].y) / (p[j].y - p[i].y);
        x[n]      = mix(p[i], p[j], t).x;
        ends[n++] = mix(uv[i], uv[j], t);
    }
    // A scanline tangent to a vertex has just that vertex's UV.
    if (n != 2)
        return (pax_vec2f){NAN, NAN};
    if (x[0] == x[1])
        return ends[0];
    return mix(ends[0], ends[1], (sample.x - x[0]) / (x[1] - x[0]));
}

static int check_quad(
    pax_buf_t              *buf,
    pax_vec2f const         p[4],
    transform_case_t const *c,
    bool                    via_rect,
    enum draw_mode          mode,
    pax_vec2f const        *corners
) {
    capture_t    capture  = {.buf = buf};
    pax_shader_t shader   = capture_shader(&capture);
    bool         paletted = pax_buf_type_info(pax_buf_get_type(buf)).fmt_type == PAX_BUF_SUBTYPE_PALETTE;
    pax_col_t    ink      = paletted ? 1 : 0xffffffffu;
    pax_background(buf, 0);
    pax_reset_2d(buf, false);
    pax_vec2f uv[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    pax_vec2f physical[4];
    for (int i = 0; i < 4; i++) {
        physical[i] = pax_orient_det_vec2f(buf, p[i]);
        // For non-parallelograms use an affine UV field independent of triangulation.
        if (corners)
            uv[i] = corners[i];
        else if (!c)
            uv[i] = (pax_vec2f){p[i].x / SIZE, p[i].y / SIZE};
        if (mode == SWAPPED)
            uv[i] = (pax_vec2f){uv[i].y, uv[i].x};
    }
    pax_quadf mapping = quad(uv);
    if (via_rect) {
        pax_rectf r = c->rect;
        pax_apply_2d(buf, c->matrix);
        if (mode == SOLID)
            pax_draw_rect(buf, ink, r.x, r.y, r.w, r.h);
        else
            pax_shade_rect(buf, ink, &shader, mode == SHADED ? NULL : &mapping, r.x, r.y, r.w, r.h);
    } else {
        if (mode == SOLID)
            pax_dispatch_unshaded_quad(buf, ink, quad(physical));
        else
            pax_dispatch_shaded_quad(buf, ink, quad(physical), &shader, mapping);
    }
    pax_join();
    TEST_ASSERT(!capture.overflow);
    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            bool  inside = contains(p, px, py);
            float s = px / SIZE, t = py / SIZE;
            if (corners && inside && mode != SOLID) {
                pax_vec2f sample   = pax_orient_det_vec2f(buf, (pax_vec2f){px, py});
                pax_vec2f expected = scanline_uv(physical, corners, sample);
                s                  = expected.x;
                t                  = expected.y;
            } else if (c && inside) {
                // Invert the affine transform at the sample, preserving signed extents.
                matrix_2d_t m  = c->matrix;
                float       dx = px - m.a2, dy = py - m.b2;
                float       det = m.a0 * m.b1 - m.a1 * m.b0;
                s               = ((m.b1 * dx - m.a1 * dy) / det - c->rect.x) / c->rect.w;
                t               = ((m.a0 * dy - m.b0 * dx) / det - c->rect.y) / c->rect.h;
            }
            TEST_RETRHOW(check_sample(&capture, mode, x, y, inside, s, t));
        }
    }
    TEST_OK();
}

static int run_modes(
    pax_buf_t              *buf,
    char const             *name,
    pax_vec2f const         p[4],
    transform_case_t const *c,
    bool                    via_rect,
    pax_vec2f const        *corners
) {
    int status = 0;
    for (int mode = SOLID; mode <= SWAPPED; mode++) {
        if (check_quad(buf, p, c, via_rect, mode, corners)) {
            test_failure_context(
                "%s, %s, %s",
                name,
                via_rect ? "transformed rectangle" : "direct quad",
                mode == SOLID    ? "solid"
                : mode == SHADED ? "shaded"
                                 : "swapped UV"
            );
            status = 1;
        }
    }
    return status;
}

static int sampling_test(pax_buf_t *buf) {
    pax_vec2i dims = pax_buf_get_dims(buf);
    if (dims.x < SIZE || dims.y < SIZE)
        TEST_SKIPPED();
    pax_clip(buf, 0, 0, SIZE, SIZE);
    static transform_case_t const cases[] = {
        {"quarter turn", {0, 0, 4, 3}, {.arr = {0, -1, 5.5f, 1, 0, 1.5f}}},
        {"scaled 45 degree rotation", {0, 0, 3, 3}, {.arr = {1, -1, 4, 1, 1, 0}}},
        {"horizontal shear", {0.125f, 0.375f, 4, 3}, {.arr = {1, 0.5f, 0.25f, 0, 1, 0.125f}}},
        {"vertical shear, negative width", {5, 1, -4, 3}, {.arr = {1, 0, 0.375f, 0.5f, 1, 0.625f}}},
        {"clipped shear, negative height", {0, 4, 7, -4}, {.arr = {1, 0.5f, -0.75f, -0.25f, 1, 0.5f}}},
        {"reflection", {0, 0, 3, 4}, {.arr = {0, 1, 1.25f, 1, 0, 0.75f}}},
    };
    int status = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        transform_case_t const *c = &cases[i];
        pax_rectf               r = c->rect;
        matrix_2d_t             m = c->matrix;
        pax_vec2f               p[4];
        for (int j = 0; j < 4; j++) {
            float x = r.x + ((j == 1 || j == 2) ? r.w : 0), y = r.y + (j >= 2 ? r.h : 0);
            p[j] = (pax_vec2f){m.a0 * x + m.a1 * y + m.a2, m.b0 * x + m.b1 * y + m.b2};
        }
        status |= run_modes(buf, c->name, p, c, false, NULL);
        status |= run_modes(buf, c->name, p, c, true, NULL);
    }
    pax_vec2f const trapezoid[4]  = {{1.5f, 0.5f}, {5.5f, 0.5f}, {7, 6.5f}, {0, 6.5f}};
    pax_vec2f const skew[4]       = {{0.25f, 2.5f}, {4.75f, 0.125f}, {7.5f, 4.25f}, {2.5f, 7.625f}};
    status                       |= run_modes(buf, "trapezoid", trapezoid, NULL, false, NULL);
    status                       |= run_modes(buf, "irregular", skew, NULL, false, NULL);

    // Strictly convex, no parallel edges. Exercise both windings and both
    // adjacent and opposite top/bottom extrema.
    static struct {
        char const *name;
        pax_vec2f   p[4];
    } const convex[] = {
        {"asymmetric kite", {{0.375f, 3.125f}, {2.625f, 0.25f}, {7.75f, 2.375f}, {4.125f, 7.625f}}},
        {"adjacent extrema", {{1.25f, 0.125f}, {6.625f, 2.25f}, {7.25f, 4.875f}, {0.375f, 7.75f}}},
        {"clipped convex", {{-1.25f, 2.125f}, {3.375f, -1.75f}, {9.5f, 5.25f}, {2.75f, 8.625f}}},
        {"pixel center vertices", {{0.5f, 4.5f}, {3.5f, 0.5f}, {7.5f, 2.5f}, {5.5f, 7.5f}}},
    };
    static pax_vec2f const corners[4]     = {{0.125f, 0.25f}, {0.875f, 0.125f}, {1, 0.75f}, {0.375f, 1}};
    pax_vec2f const        reversed_uv[4] = {corners[0], corners[3], corners[2], corners[1]};
    for (size_t i = 0; i < sizeof(convex) / sizeof(*convex); i++) {
        pax_vec2f const *p            = convex[i].p;
        pax_vec2f        reversed[4]  = {p[0], p[3], p[2], p[1]};
        status                       |= run_modes(buf, convex[i].name, p, NULL, false, corners);
        int rc                        = run_modes(buf, convex[i].name, reversed, NULL, false, reversed_uv);
        if (rc)
            test_failure_context("reversed winding");
        status |= rc;
    }
    return status;
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, sampling_test);
}
