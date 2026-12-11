#include "pax_text.h"
#include "testcase.h"

#if CONFIG_PAX_COMPILE_MATRIX
enum { ITERATIONS = 10000 };
static uint32_t const seed = 0x7d4284abu;

static uint32_t next_random(uint32_t *state) {
    uint32_t value = *state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    return *state = value;
}

static bool contains(pax_recti rect, pax_vec2i pixel) {
    return pixel.x >= rect.x && pixel.x - rect.x < rect.w
        && pixel.y >= rect.y && pixel.y - rect.y < rect.h;
}

static matrix_2d_t random_matrix(uint32_t *state, unsigned mode, pax_vec2i dims) {
    matrix_2d_t matrix = matrix_2d_identity();
    if (mode == 0) {
        return matrix;
    }

    int const tx = (int)(next_random(state) % 17) - 8;
    int const ty = (int)(next_random(state) % 17) - 8;
    matrix.a2 = tx ? tx : 1;
    matrix.b2 = ty;
    if (mode >= 2) {
        matrix.a0 = (2 + next_random(state) % 6) * 0.25f;
        matrix.b1 = (2 + next_random(state) % 6) * 0.25f;
        if (matrix.a0 == 1 && matrix.b1 == 1) {
            matrix.a0 = 1.5f;
        }
    }
    if (mode == 3) {
        matrix.a1 = (1 + next_random(state) % 3) * 0.125f;
        matrix.b0 = -(float)(1 + next_random(state) % 3) * 0.125f;
    }

    // Keep the transform centered on the framebuffer before adding translation.
    float const cx = dims.x * 0.5f;
    float const cy = dims.y * 0.5f;
    matrix.a2 += (1 - matrix.a0) * cx - matrix.a1 * cy;
    matrix.b2 += (1 - matrix.b1) * cy - matrix.b0 * cx;
    return matrix;
}

static int dirty_fuzzer(pax_buf_t *gfx) {
    static char const *const primitives[] = {"line", "rectangle", "triangle", "text"};
    static char const *const strings[] = {"Ag", "8?", "Wj", "Ty", "a0"};
    static float const scales[] = {1, 2, 0.75f, 1.5f};
    pax_vec2i const dims = pax_buf_get_dims(gfx);
    pax_buf_type_info_t const info = pax_buf_type_info(pax_buf_get_type(gfx));
    pax_col_t const color = info.fmt_type == PAX_BUF_SUBTYPE_PALETTE ? 1 : 0xffffffffu;
    uint32_t state = seed;
    unsigned failures = 0;
    unsigned snapshots = 0;

    for (unsigned i = 0; i < ITERATIONS; i++) {
        // Start with every text scale paired with every matrix class.
        unsigned const mode = i < 16 ? i / 4 : next_random(&state) % 4;
        unsigned const primitive = i < 16 ? 3 : next_random(&state) % 4;
        matrix_2d_t const matrix = random_matrix(&state, mode, dims);
        pax_recti clip;
        clip.x = (int)(next_random(&state) % dims.x) - dims.x / 4;
        clip.y = (int)(next_random(&state) % dims.y) - dims.y / 4;
        clip.w = next_random(&state) % ((unsigned)dims.x + 1);
        clip.h = next_random(&state) % ((unsigned)dims.y + 1);
        pax_vec2i points[3];
        for (size_t j = 0; j < sizeof(points) / sizeof(points[0]); j++) {
            points[j].x = (int)(next_random(&state) % dims.x);
            points[j].y = (int)(next_random(&state) % dims.y);
        }
        if (i < 16) {
            // Keep the text origin in a broad clip for the scheduled combinations.
            clip.x = next_random(&state) % (1 + dims.x / 8);
            clip.y = next_random(&state) % (1 + dims.y / 8);
            clip.w = dims.x - 2 * clip.x;
            clip.h = dims.y - 2 * clip.y;
            points[0] = (pax_vec2i){dims.x / 2, dims.y / 2};
        }

        pax_background(gfx, 0);
        pax_mark_clean(gfx);
        pax_set_clip(gfx, clip);
        pax_reset_2d(gfx, false);
        pax_apply_2d(gfx, matrix);

        pax_font_t const *font = NULL;
        char const *string = NULL;
        float scale = 0;
        switch (primitive) {
            case 0:
                pax_draw_line(gfx, color, points[0].x, points[0].y, points[1].x, points[1].y);
                break;
            case 1:
                pax_draw_rect(gfx, color, points[0].x, points[0].y, points[1].x + 1.0f, points[1].y + 1.0f);
                break;
            case 2:
                pax_draw_tri(gfx, color, points[0].x, points[0].y, points[1].x, points[1].y, points[2].x, points[2].y);
                break;
            case 3:
                font = test_fonts[next_random(&state) % test_font_count];
                string = strings[next_random(&state) % (sizeof(strings) / sizeof(strings[0]))];
                scale = scales[i < 16 ? i % 4 : next_random(&state) % 4];
                pax_draw_text(gfx, color, font, font->default_size * scale, points[0].x, points[0].y, string);
                break;
        }
        pax_join();

        pax_recti const dirty = pax_get_dirty(gfx);
        pax_recti const active_clip = pax_get_clip(gfx);
        bool missed = false;
        bool clip_overdraw = false;
        for (int y = 0; y < dims.y && !missed; y++) {
            for (int x = 0; x < dims.x; x++) {
                if (!pax_get_pixel_raw(gfx, x, y)) {
                    continue;
                }
                if (snapshots < 10 && !contains(active_clip, (pax_vec2i){x, y})) {
                    clip_overdraw = true;
                }
                pax_vec2i const pixel = pax_orient_det_vec2i(gfx, (pax_vec2i){x, y});
                if (contains(dirty, pixel)) {
                    continue;
                }
                missed = true;
                if (failures++ == 0) {
                    test_failure_message(__FILE_NAME__, __LINE__, NULL,
                                         "seed %#x iteration %u: %s changed logical pixel (%d, %d) outside dirty bounds",
                                         (unsigned)seed, i, primitives[primitive], x, y);
                    test_failure_context("dirty rectangle (%d, %d, %d, %d), logical clip (%d, %d, %d, %d)",
                                         dirty.x, dirty.y, dirty.w, dirty.h, clip.x, clip.y, clip.w, clip.h);
                    test_failure_context("matrix [%g %g %g; %g %g %g]",
                                         matrix.a0, matrix.a1, matrix.a2, matrix.b0, matrix.b1, matrix.b2);
                    test_failure_context("draw inputs (%d, %d), (%d, %d), (%d, %d)",
                                         points[0].x, points[0].y, points[1].x, points[1].y, points[2].x, points[2].y);
                    if (font) {
                        test_failure_context("font %s, text '%s', scale %g", font->name, string, scale);
                    }
                }
                break;
            }
        }
        if (snapshots < 10 && (missed || clip_overdraw)) {
            char label[32];
            snprintf(label, sizeof(label), "iteration-%05u", i);
            test_save_snapshot(gfx, "dirty-fuzzer", label);
            snapshots++;
        }
    }

    if (failures) {
        test_failure_context("%u of %u iterations changed pixels outside the dirty rectangle", failures, ITERATIONS);
        return 1;
    }
    TEST_OK();
}
#else
static int dirty_fuzzer(pax_buf_t *gfx) {
    (void)gfx;
    printf("Dirty fuzzer requires matrix support\n");
    TEST_SKIPPED();
}
#endif

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, dirty_fuzzer);
}
