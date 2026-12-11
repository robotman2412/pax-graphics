
// SPDX-License-Identifier: MIT

#include "pax_renderer.h"

#include "pax_gfx.h"
#include "pax_internal.h"
#include "pax_matrix.h"
#include "renderer/pax_renderer_soft.h"

#define DEFAULT_RENDERER_ONLY !CONFIG_PAX_COMPILE_ASYNC_RENDERER && !CONFIG_PAX_COMPILE_ESP32P4_PPA_RENDERER



#if DEFAULT_RENDERER_ONLY
    #define implicit_dirty       true
    #define RENDERFUNC(function) pax_swr_##function
#else
static bool                       implicit_dirty = true;
static pax_render_engine_t const *renderer       = &pax_render_engine_soft;
static pax_render_funcs_t const  *renderfunc     = &pax_render_funcs_soft;
    #define RENDERFUNC(function) renderfunc->function
#endif

// Background fill.
void pax_dispatch_background(pax_buf_t *buf, pax_col_t color) {
    if (implicit_dirty) {
        pax_mark_dirty0(buf);
    }
    RENDERFUNC(background)(buf, color);
}

// Draw a solid-colored line.
void pax_dispatch_unshaded_line(pax_buf_t *buf, pax_col_t color, pax_linef shape) {
    if (implicit_dirty) {
        pax_mark_dirty1_clamped(buf, (int)floorf(shape.x0 + 0.5f), (int)floorf(shape.y0 + 0.5f));
        pax_mark_dirty1_clamped(buf, (int)floorf(shape.x1 + 0.5f), (int)floorf(shape.y1 + 0.5f));
    }
    RENDERFUNC(unshaded_line)(buf, color, shape);
}

// Draw a solid-colored rectangle.
void pax_dispatch_unshaded_rect(pax_buf_t *buf, pax_col_t color, pax_rectf shape) {
    if (implicit_dirty) {
        pax_vec2f min = {shape.x, shape.y};
        pax_vec2f max = {shape.x + shape.w, shape.y + shape.h};
        pax_mark_dirty2_clipped(
            buf,
            (int)floorf(min.x),
            (int)floorf(min.y),
            (int)ceilf(max.x) - (int)floorf(min.x),
            (int)ceilf(max.y) - (int)floorf(min.y)
        );
    }
    RENDERFUNC(unshaded_rect)(buf, color, shape);
}

// Draw a solid-colored quad.
void pax_dispatch_unshaded_quad(pax_buf_t *buf, pax_col_t color, pax_quadf shape) {
    if (implicit_dirty) {
        pax_vec2f min = {
            fminf(fminf(shape.x0, shape.x1), fminf(shape.x2, shape.x3)),
            fminf(fminf(shape.y0, shape.y1), fminf(shape.y2, shape.y3)),
        };
        pax_vec2f max = {
            fmaxf(fmaxf(shape.x0, shape.x1), fmaxf(shape.x2, shape.x3)),
            fmaxf(fmaxf(shape.y0, shape.y1), fmaxf(shape.y2, shape.y3)),
        };
        pax_mark_dirty2_clipped(
            buf,
            (int)floorf(min.x),
            (int)floorf(min.y),
            (int)ceilf(max.x) - (int)floorf(min.x),
            (int)ceilf(max.y) - (int)floorf(min.y)
        );
    }
    RENDERFUNC(unshaded_quad)(buf, color, shape);
}

// Draw a solid-colored triangle.
void pax_dispatch_unshaded_tri(pax_buf_t *buf, pax_col_t color, pax_trif shape) {
    if (implicit_dirty) {
        pax_vec2f min = {
            fminf(fminf(shape.x0, shape.x1), shape.x2),
            fminf(fminf(shape.y0, shape.y1), shape.y2),
        };
        pax_vec2f max = {
            fmaxf(fmaxf(shape.x0, shape.x1), shape.x2),
            fmaxf(fmaxf(shape.y0, shape.y1), shape.y2),
        };
        pax_mark_dirty2_clipped(
            buf,
            (int)floorf(min.x),
            (int)floorf(min.y),
            (int)ceilf(max.x) - (int)floorf(min.x),
            (int)ceilf(max.y) - (int)floorf(min.y)
        );
    }
    RENDERFUNC(unshaded_tri)(buf, color, shape);
}


// Draw a line with a shader.
void pax_dispatch_shaded_line(
    pax_buf_t *buf, pax_col_t color, pax_linef shape, pax_shader_t const *shader, pax_linef uv
) {
    if (implicit_dirty) {
        pax_mark_dirty1_clamped(buf, shape.x0, shape.y0);
        pax_mark_dirty1_clamped(buf, shape.x1, shape.y1);
    }
    RENDERFUNC(shaded_line)(buf, color, shape, shader, uv);
}

// Draw a rectangle with a shader.
void pax_dispatch_shaded_rect(
    pax_buf_t *buf, pax_col_t color, pax_rectf shape, pax_shader_t const *shader, pax_quadf uv
) {
    if (implicit_dirty) {
        pax_vec2f min = {shape.x, shape.y};
        pax_vec2f max = {shape.x + shape.w, shape.y + shape.h};
        pax_mark_dirty2_clipped(
            buf,
            (int)floorf(min.x),
            (int)floorf(min.y),
            (int)ceilf(max.x) - (int)floorf(min.x),
            (int)ceilf(max.y) - (int)floorf(min.y)
        );
    }
    RENDERFUNC(shaded_rect)(buf, color, shape, shader, uv);
}

// Draw a quad with a shader.
void pax_dispatch_shaded_quad(
    pax_buf_t *buf, pax_col_t color, pax_quadf shape, pax_shader_t const *shader, pax_quadf uv
) {
    if (implicit_dirty) {
        pax_vec2f min = {
            fminf(fminf(shape.x0, shape.x1), fminf(shape.x2, shape.x3)),
            fminf(fminf(shape.y0, shape.y1), fminf(shape.y2, shape.y3)),
        };
        pax_vec2f max = {
            fmaxf(fmaxf(shape.x0, shape.x1), fmaxf(shape.x2, shape.x3)),
            fmaxf(fmaxf(shape.y0, shape.y1), fmaxf(shape.y2, shape.y3)),
        };
        pax_mark_dirty2_clipped(
            buf,
            (int)floorf(min.x),
            (int)floorf(min.y),
            (int)ceilf(max.x) - (int)floorf(min.x),
            (int)ceilf(max.y) - (int)floorf(min.y)
        );
    }
    RENDERFUNC(shaded_quad)(buf, color, shape, shader, uv);
}

// Draw a triangle with a shader.
void pax_dispatch_shaded_tri(pax_buf_t *buf, pax_col_t color, pax_trif shape, pax_shader_t const *shader, pax_trif uv) {
    if (implicit_dirty) {
        pax_vec2f min = {
            fminf(fminf(shape.x0, shape.x1), shape.x2),
            fminf(fminf(shape.y0, shape.y1), shape.y2),
        };
        pax_vec2f max = {
            fmaxf(fmaxf(shape.x0, shape.x1), shape.x2),
            fmaxf(fmaxf(shape.y0, shape.y1), shape.y2),
        };
        pax_mark_dirty2_clipped(
            buf,
            (int)floorf(min.x),
            (int)floorf(min.y),
            (int)ceilf(max.x) - (int)floorf(min.x),
            (int)ceilf(max.y) - (int)floorf(min.y)
        );
    }
    RENDERFUNC(shaded_tri)(buf, color, shape, shader, uv);
}


// Draw an axis-aligned image with fractional scaling.
void pax_dispatch_scaled_image(
    pax_buf_t *base, pax_buf_t const *top, pax_recti base_pos, pax_orientation_t top_orientation, bool assume_opaque
) {
    if (implicit_dirty) {
        pax_mark_dirty2_clipped(base, base_pos.x, base_pos.y, base_pos.w, base_pos.h);
    }
    RENDERFUNC(scaled_image)(base, top, base_pos, top_orientation, assume_opaque);
}

// Draw a sprite; like a blit, but use color blending if applicable.
void pax_dispatch_sprite(
    pax_buf_t *base, pax_buf_t const *top, pax_recti base_pos, pax_orientation_t top_orientation, pax_vec2i top_pos
) {
    if (implicit_dirty) {
        pax_mark_dirty2_clipped(base, base_pos.x, base_pos.y, base_pos.w, base_pos.h);
    }
    RENDERFUNC(sprite)(base, top, base_pos, top_orientation, top_pos);
}

// Perform a buffer copying operation with a PAX buffer.
void pax_dispatch_blit(
    pax_buf_t *base, pax_buf_t const *top, pax_recti base_pos, pax_orientation_t top_orientation, pax_vec2i top_pos
) {
    if (implicit_dirty) {
        pax_mark_dirty2_clipped(base, base_pos.x, base_pos.y, base_pos.w, base_pos.h);
    }
    RENDERFUNC(blit)(base, top, base_pos, top_orientation, top_pos);
}

// Perform a buffer copying operation with an unmanaged user buffer.
void pax_dispatch_blit_raw(
    pax_buf_t        *base,
    void const       *top,
    pax_vec2i         top_dims,
    pax_recti         base_pos,
    pax_orientation_t top_orientation,
    pax_vec2i         top_pos
) {
    if (implicit_dirty) {
        pax_mark_dirty2_clipped(base, base_pos.x, base_pos.y, base_pos.w, base_pos.h);
    }
    RENDERFUNC(blit_raw)(base, top, top_dims, base_pos, top_orientation, top_pos);
}

// Blit one or more characters of text in the bitmapped format.
void pax_dispatch_blit_char(pax_buf_t *buf, pax_col_t color, pax_vec2i pos, int scale, pax_text_rsdata_t rsdata) {
    if (implicit_dirty) {
        pax_mark_dirty2_clipped(buf, pos.x, pos.y, rsdata.w, rsdata.h);
    }
    RENDERFUNC(blit_char)(buf, color, pos, scale, rsdata);
}

// Draw a string of text in the bitmapped format.
pax_2vec2f pax_dispatch_text(
    pax_buf_t *buf,
#if CONFIG_PAX_COMPILE_MATRIX
    matrix_2d_t matrix,
#endif
    pax_col_t         color,
    pax_font_t const *font,
    float             font_size,
    pax_vec2f         pos,
    char const       *text,
    size_t            text_len,
    pax_align_t       halign,
    pax_align_t       valign,
    ptrdiff_t         cursorpos
) {

    pax_text_render_t ctx = {
        .buf = buf,
#if CONFIG_PAX_COMPILE_MATRIX
        .matrix = matrix,
#endif
        .do_render  = false,
        .mark_dirty = implicit_dirty,
        .font       = font,
        .font_size  = font_size,
    };
    pax_2vec2f dim = pax_internal_text_generic(&ctx, pos, text, text_len, cursorpos, halign, valign);
#if CONFIG_PAX_COMPILE_MATRIX
    RENDERFUNC(text)(buf, matrix, color, font, font_size, pos, text, text_len, halign, valign, cursorpos);
#else
    RENDERFUNC(text)(buf, color, font, font_size, pos, text, text_len, halign, valign, cursorpos);
#endif
    return dim;
}



#if DEFAULT_RENDERER_ONLY

// Wait for all pending drawing operations to finish.
void pax_join() {
    // Nothing to do; default renderer is completely synchronous.
}


// Change the active render engine.
void pax_set_renderer(pax_render_engine_t const *new_renderer, void *init_cookie) {
    (void)new_renderer;
    (void)init_cookie;
    PAX_LOGW("pax", "Only default renderer is compiled; pax_set_renderer call ignored");
}

#else

// Wait for all pending drawing operations to finish.
void pax_join() {
    if (renderfunc->join) {
        renderfunc->join();
    }
}


// Change the active render engine.
void pax_set_renderer(pax_render_engine_t const *new_renderer, void *init_cookie) {
    if (renderer->deinit) {
        renderer->deinit();
    }
    implicit_dirty = new_renderer->implicit_dirty;
    renderfunc     = new_renderer->init(init_cookie);
    renderer       = new_renderer;
}

#endif
