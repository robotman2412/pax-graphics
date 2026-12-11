#include "pax_text.h"
#include "testcase.h"

static int check_glyph(pax_buf_t *gfx, pax_buf_t *reference, pax_recti frame, pax_col_t color,
                       pax_col_t mask, pax_font_t const *font, char const *glyph) {
    pax_background(reference, 0);
    pax_draw_text(reference, color, font, font->default_size, 1, 1, glyph);
    pax_recti const ink = test_ink_bounds(reference, frame, mask);
    TEST_ASSERT(ink.w >= 3 && ink.h >= 3, "%s glyph '%s' needs visible ink across both axes", font->name, glyph);

    pax_recti const clip = {ink.x + 1, ink.y + 1, ink.w - 2, ink.h - 2};
    TEST_ASSERT(test_ink_bounds(reference, clip, mask).w > 0, "%s glyph '%s' needs ink inside the clip",
                font->name, glyph);
    for (int y = 0; y < frame.h; y++) {
        for (int x = 0; x < frame.w; x++) {
            if (x < clip.x || x >= clip.x + clip.w || y < clip.y || y >= clip.y + clip.h) {
                pax_set_pixel_raw(reference, 0, x, y);
            }
        }
    }

    pax_background(gfx, 0);
    pax_set_clip(gfx, clip);
    pax_draw_text(gfx, color, font, font->default_size, 1, 1, glyph);
    pax_join();
    for (int y = 0; y < frame.h; y++) {
        for (int x = 0; x < frame.w; x++) {
            pax_col_t const actual = pax_get_pixel_raw(gfx, x, y);
            pax_col_t const expected = pax_get_pixel_raw(reference, x, y);
            TEST_ASSERT(actual == expected, "%s glyph '%s' at logical pixel (%d, %d): got %#x, expected %#x",
                        font->name, glyph, x, y, (unsigned)actual, (unsigned)expected);
        }
    }
    TEST_OK();
}

static int text_underdraw_test(pax_buf_t *gfx) {
    pax_vec2i const dims = pax_buf_get_dims(gfx);
    if (dims.x < 16 || dims.y < 16) {
        printf("Text underdraw requires a framebuffer at least 16x16\n");
        TEST_SKIPPED();
    }

    pax_buf_type_t const type = pax_buf_get_type(gfx);
    pax_buf_t reference;
    TEST_ASSERT(pax_buf_init(&reference, NULL, dims.x, dims.y, type), "could not initialize the reference framebuffer");
    pax_buf_reversed(&reference, gfx->reverse_endianness);
    pax_buf_type_info_t const info = pax_buf_type_info(type);
    bool const paletted = info.fmt_type == PAX_BUF_SUBTYPE_PALETTE;
    if (paletted) {
        size_t palette_len;
        pax_col_t const *palette = pax_buf_get_palette(gfx, &palette_len);
        pax_buf_set_palette_rom(&reference, palette, palette_len);
    }

    pax_col_t const color = paletted ? 1 : 0xffffffffu;
    pax_col_t const mask = info.a ? 0xffffffffu : 0x00ffffffu;
    pax_recti const frame = {0, 0, dims.x, dims.y};
    char const *const glyphs[] = {"A", "g", "8"};
    int status = 0;
    for (size_t i = 0; i < test_font_count; i++) {
        for (size_t j = 0; j < sizeof(glyphs) / sizeof(glyphs[0]); j++) {
            status |= check_glyph(gfx, &reference, frame, color, mask, test_fonts[i], glyphs[j]);
        }
    }
    pax_buf_destroy(&reference);
    return status;
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, text_underdraw_test);
}
