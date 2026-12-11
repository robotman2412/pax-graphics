#include "pax_text.h"
#include "testcase.h"

static int check_glyph(pax_buf_t *gfx, pax_recti frame, pax_col_t color, pax_col_t mask,
                       pax_font_t const *font, char const *glyph) {
    pax_noclip(gfx);
    pax_background(gfx, 0);
    pax_draw_text(gfx, color, font, font->default_size, 1, 1, glyph);
    pax_recti const ink = test_ink_bounds(gfx, frame, mask);
    TEST_ASSERT(ink.w >= 2 && ink.h >= 2, "%s glyph '%s' needs visible ink across both axes", font->name, glyph);

    // Cut one pixel off each ink edge in turn, ensuring each clip cuts real ink.
    struct {
        char const *side;
        pax_recti clip;
    } const cases[] = {
        {"left",   {ink.x + 1, ink.y,     ink.w - 1, ink.h}},
        {"right",  {ink.x,     ink.y,     ink.w - 1, ink.h}},
        {"top",    {ink.x,     ink.y + 1, ink.w,     ink.h - 1}},
        {"bottom", {ink.x,     ink.y,     ink.w,     ink.h - 1}},
    };

    int status = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        pax_recti const clip = cases[i].clip;
        pax_background(gfx, 0);
        pax_set_clip(gfx, clip);
        pax_draw_text(gfx, color, font, font->default_size, 1, 1, glyph);
        if (test_clip_spillage(gfx, clip)) {
            test_failure_context("%s glyph '%s', clipped at the %s", font->name, glyph, cases[i].side);
            status = 1;
        }
        if (test_ink_bounds(gfx, clip, mask).w == 0) {
            test_failure_message(__FILE_NAME__, __LINE__, NULL, "%s glyph '%s' drew no ink inside the %s clip",
                                 font->name, glyph, cases[i].side);
            status = 1;
        }
    }
    return status;
}

static int text_overdraw_test(pax_buf_t *gfx) {
    pax_vec2i const dims = pax_buf_get_dims(gfx);
    if (dims.x < 16 || dims.y < 16) {
        printf("Text overdraw requires a framebuffer at least 16x16\n");
        TEST_SKIPPED();
    }

    pax_buf_type_info_t const info = pax_buf_type_info(pax_buf_get_type(gfx));
    bool const paletted = info.fmt_type == PAX_BUF_SUBTYPE_PALETTE;
    pax_col_t const color = paletted ? 1 : 0xffffffffu;
    pax_col_t const mask = info.a ? 0xffffffffu : 0x00ffffffu;
    pax_recti const frame = {0, 0, dims.x, dims.y};
    char const *const glyphs[] = {"A", "g", "8"};

    int status = 0;
    for (size_t i = 0; i < test_font_count; i++) {
        for (size_t j = 0; j < sizeof(glyphs) / sizeof(glyphs[0]); j++) {
            status |= check_glyph(gfx, frame, color, mask, test_fonts[i], glyphs[j]);
        }
    }
    return status;
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, text_overdraw_test);
}
