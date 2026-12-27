
// SPDX-License-Identifier: MIT

#include "renderer/pax_renderer_soft.h"

#include "helpers/pax_drawing_helpers.h"
#include "pax_config.h"
#include "pax_internal.h"
#include "pax_orientation.h"
#include "pax_types.h"

#include <math.h>

PAX_IGNORED_WARNINGS



// Set the render engine to synchronous software renderer.
void pax_set_render_engine_default() {
    pax_set_renderer(&pax_render_engine_soft, NULL);
}



// Background fill.
void pax_swr_background(pax_buf_t *buf, pax_col_t color) {
    uint32_t value;
    if (buf->type_info.fmt_type == PAX_BUF_SUBTYPE_PALETTE) {
        if (color > buf->palette_size)
            value = 0;
        else
            value = color;
    } else {
        value = buf->col2buf(buf, color);
    }

    if (value == 0) {
        memset(buf->buf, 0, pax_buf_calc_size_dynamic(buf->width, buf->height, buf->type));
    } else {
        buf->range_setter(buf, value, 0, buf->width * buf->height);
    }
}

// Draw a solid-colored line.
void pax_swr_unshaded_line(pax_buf_t *buf, pax_col_t color, pax_linef shape) {
    pax_line_unshaded(buf, color, shape.x0, shape.y0, shape.x1, shape.y1);
}

#define PAX_TEMPLATE_NAME      pax_swr_unshaded_rect
#define PAX_TEMPLATE_SHADED    false
#define PAX_TEMPLATE_INTERLACE false
#include "template/pax_rect_template.inc"

// // Draw a solid-colored rectangle.
// void pax_swr_unshaded_rect(pax_buf_t *buf, pax_col_t color, pax_rectf shape) {
//     pax_rect_unshaded(buf, color, shape.x, shape.y, shape.w, shape.h);
// }

// Draw a solid-colored quad.
void pax_swr_unshaded_quad(pax_buf_t *buf, pax_col_t color, pax_quadf shape) {
    pax_quad_unshaded(buf, color, shape.x0, shape.y0, shape.x1, shape.y1, shape.x2, shape.y2, shape.x3, shape.y3);
}

// Draw a solid-colored triangle.
void pax_swr_unshaded_tri(pax_buf_t *buf, pax_col_t color, pax_trif shape) {
    pax_tri_unshaded(buf, color, shape.x0, shape.y0, shape.x1, shape.y1, shape.x2, shape.y2);
}


// Draw a line with a shader.
void pax_swr_shaded_line(pax_buf_t *buf, pax_col_t color, pax_linef shape, pax_shader_t const *shader, pax_linef uv) {
    pax_line_shaded(buf, color, shader, shape.x0, shape.y0, shape.x1, shape.y1, uv.x0, uv.y0, uv.x1, uv.y1);
}

#define PAX_TEMPLATE_NAME      pax_swr_shaded_rect_uv2
#define PAX_TEMPLATE_SHADED    true
#define PAX_TEMPLATE_INTERLACE false
#define PAX_TEMPLATE_UV        2
#include "template/pax_rect_template.inc"
#define PAX_TEMPLATE_NAME      pax_swr_shaded_rect_uv1
#define PAX_TEMPLATE_SHADED    true
#define PAX_TEMPLATE_INTERLACE false
#define PAX_TEMPLATE_UV        1
#include "template/pax_rect_template.inc"
#define PAX_TEMPLATE_NAME      pax_swr_shaded_rect_uv0
#define PAX_TEMPLATE_SHADED    true
#define PAX_TEMPLATE_INTERLACE false
#define PAX_TEMPLATE_UV        0
#include "template/pax_rect_template.inc"

// Draw a rectangle with a shader.
void pax_swr_shaded_rect(pax_buf_t *buf, pax_col_t color, pax_rectf shape, pax_shader_t const *shader, pax_quadf uv) {
    // // clang-format off
    // pax_rect_shaded(
    //     buf, color, shader,
    //     shape.x, shape.y, shape.w, shape.h,
    //     uv.x0, uv.y0, uv.x1, uv.y1, uv.x2, uv.y2, uv.x3, uv.y3
    // );
    // // clang-format on
    // return;

    pax_promise_func_t fn      = (pax_promise_func_t)shader->promise_callback;
    uint32_t           promise = fn ? fn(buf, color, shader->callback_args) : 0;

    if (promise & PAX_PROMISE_IGNORE_UVS) {
        // Ignore UVs.
        pax_swr_shaded_rect_uv0(buf, color, shape, shader);
        return;
    }

    if (uv.y0 == uv.y1 && uv.y2 == uv.y3 && uv.x0 == uv.x3 && uv.x1 == uv.x2) {
        // Make some assumptions about UVs.
        pax_swr_shaded_rect_uv1(buf, color, shape, shader, (pax_2vec2f){uv.x0, uv.y0, uv.x2, uv.y2});
        return;
    }

    // Use the more expensive generic implementation.
    pax_swr_shaded_rect_uv2(buf, color, shape, shader, uv);
}

// Draw a quad with a shader.
void pax_swr_shaded_quad(pax_buf_t *buf, pax_col_t color, pax_quadf shape, pax_shader_t const *shader, pax_quadf uv) {
    // clang-format off
    pax_quad_shaded(
        buf, color, shader,
        shape.x0, shape.y0, shape.x1, shape.y1, shape.x2, shape.y2, shape.x3, shape.y3,
        uv.x0, uv.y0, uv.x1, uv.y1, uv.x2, uv.y2, uv.x3, uv.y3
    );
    // clang-format on
}

// Draw a triangle with a shader.
void pax_swr_shaded_tri(pax_buf_t *buf, pax_col_t color, pax_trif shape, pax_shader_t const *shader, pax_trif uv) {
    // clang-format off
    pax_tri_shaded(
        buf, color, shader,
        shape.x0, shape.y0, shape.x1, shape.y1, shape.x2, shape.y2,
        uv.x0, uv.y0, uv.x1, uv.y1, uv.x2, uv.y2
    );
    // clang-format on
}



// Image reading helper for `pax_swr_scaled_image`.
static inline __attribute__((always_inline)) pax_col_t
    scaled_image_get_pixel(pax_buf_t const *buf, pax_vec2f pos, pax_index_getter_t get, pax_col_conv_t conv) {
    pos.x -= 0.5f;
    pos.y -= 0.5f;

    int tex_x = floorf(pos.x);
    int tex_y = floorf(pos.y);

    int       idx0 = pax_clamped_index(buf, tex_x, tex_y);
    int       idx1 = pax_clamped_index(buf, tex_x + 1, tex_y);
    int       idx2 = pax_clamped_index(buf, tex_x + 1, tex_y + 1);
    int       idx3 = pax_clamped_index(buf, tex_x, tex_y + 1);
    uint32_t  raw0 = get(buf, idx0);
    uint32_t  raw1 = get(buf, idx1);
    uint32_t  raw2 = get(buf, idx2);
    uint32_t  raw3 = get(buf, idx3);
    pax_col_t col0 = conv(buf, raw0);
    pax_col_t col1 = conv(buf, raw1);
    pax_col_t col2 = conv(buf, raw2);
    pax_col_t col3 = conv(buf, raw3);

    uint32_t coeffx  = (pos.x - tex_x) * 255;
    uint32_t coeffy  = (pos.y - tex_y) * 255;
    coeffx          &= 255;
    coeffy          &= 255;

    pax_col_t col01_a = pax_lerp_mask(0xff00ff00, coeffx, col0, col1);
    pax_col_t col32_a = pax_lerp_mask(0xff00ff00, coeffx, col3, col2);
    pax_col_t color_a = pax_lerp_mask(0xff00ff00, coeffy, col01_a, col32_a);
    pax_col_t col01_b = pax_lerp_mask(0x00ff00ff, coeffx, col0, col1);
    pax_col_t col32_b = pax_lerp_mask(0x00ff00ff, coeffx, col3, col2);
    pax_col_t color_b = pax_lerp_mask(0x00ff00ff, coeffy, col01_b, col32_b);

    return color_a | color_b;
}

// Draw an axis-aligned image with fractional scaling.
void pax_swr_scaled_image(
    pax_buf_t *base, pax_buf_t const *top, pax_recti base_pos, pax_orientation_t top_orientation, bool assume_opaque
) {
    pax_index_getter_t tget     = top->getter;
    pax_col_conv_t     tbuf2col = top->buf2col;
    pax_index_getter_t bget     = base->getter;
    pax_index_setter_t bset     = base->setter;
    pax_col_conv_t     bcol2buf = base->col2buf;
    pax_col_conv_t     bbuf2col = base->buf2col;

    pax_vec2f tex_start, tex_end;
    bool      swap_xy = false;

    switch (top_orientation & 3) {
        case PAX_O_UPRIGHT:
            tex_start = (pax_vec2f){0, 0};
            tex_end   = (pax_vec2f){1, 1};
            swap_xy   = false;
            break;
        case PAX_O_ROT_CCW:
            tex_start = (pax_vec2f){1, 0};
            tex_end   = (pax_vec2f){0, 1};
            swap_xy   = true;
            break;
        case PAX_O_ROT_HALF:
            tex_start = (pax_vec2f){1, 1};
            tex_end   = (pax_vec2f){0, 0};
            swap_xy   = false;
            break;
        case PAX_O_ROT_CW:
            tex_start = (pax_vec2f){0, 1};
            tex_end   = (pax_vec2f){1, 0};
            swap_xy   = true;
            break;
        default: __builtin_unreachable();
    }
    if (top_orientation & 4) {
        tex_start = (pax_vec2f){1 - tex_start.x, tex_start.y};
        tex_end   = (pax_vec2f){1 - tex_end.x, tex_end.y};
    }
    tex_start.x *= top->width;
    tex_start.y *= top->height;
    tex_end.x   *= top->width;
    tex_end.y   *= top->height;

    {
        float dx = (tex_end.x - tex_start.x) / base_pos.w;
        float dy = (tex_end.y - tex_start.y) / base_pos.h;

        if (base_pos.x < base->clip.x) {
            int diff = base->clip.x - base_pos.x;
            if (top_orientation & 1) {
                tex_start.y += diff * dy;
            } else {
                tex_start.x += diff * dx;
            }
            base_pos.w -= diff;
            base_pos.x += diff;
        }
        if (base_pos.x + base_pos.w > base->clip.x + base->clip.w) {
            int diff = (base_pos.x + base_pos.w) - (base->clip.x + base->clip.w);
            if (top_orientation & 1) {
                tex_end.y -= diff * dy;
            } else {
                tex_end.x -= diff * dx;
            }
            base_pos.w -= diff;
        }
        if (base_pos.y < base->clip.y) {
            int diff = base->clip.y - base_pos.y;
            if (top_orientation & 1) {
                tex_start.x += diff * dx;
            } else {
                tex_start.y += diff * dy;
            }
            base_pos.h -= diff;
            base_pos.y += diff;
        }
        if (base_pos.y + base_pos.h > base->clip.y + base->clip.h) {
            int diff = (base_pos.y + base_pos.h) - (base->clip.y + base->clip.h);
            if (top_orientation & 1) {
                tex_end.x -= diff * dx;
            } else {
                tex_end.y -= diff * dy;
            }
            base_pos.h -= diff;
        }
        if (base_pos.w < 0 || base_pos.h < 0) {
            return;
        }
    }

    pax_vec2f tex_dx = {0};
    pax_vec2f tex_dy = {0};
    if (!swap_xy) {
        tex_dx.x = (tex_end.x - tex_start.x) / base_pos.w;
        tex_dy.y = (tex_end.y - tex_start.y) / base_pos.h;
    } else {
        tex_dy.x = (tex_end.x - tex_start.x) / base_pos.h;
        tex_dx.y = (tex_end.y - tex_start.y) / base_pos.w;
    }
    tex_dy.x -= base_pos.w * tex_dx.x;
    tex_dy.y -= base_pos.w * tex_dx.y;

    int       bindex  = base_pos.x + base->width * base_pos.y;
    pax_vec2f tex_pos = tex_start;
    for (int y = base_pos.y; y < base_pos.y + base_pos.h; y++) {
        for (int x = base_pos.x; x < base_pos.x + base_pos.w; x++) {
            pax_col_t col = scaled_image_get_pixel(top, tex_pos, tget, tbuf2col);
            if (!assume_opaque) {
                col = pax_col_merge_inlined(bbuf2col(base, bget(base, bindex)), col);
            }
            bset(base, bcol2buf(base, col), bindex);
            bindex++;

            tex_pos.x += tex_dx.x;
            tex_pos.y += tex_dx.y;
        }
        bindex    += base->width - base_pos.w;
        tex_pos.x += tex_dy.x;
        tex_pos.y += tex_dy.y;
    }
}

// Read a single pixel from a raw buffer type by index.
__attribute__((always_inline)) static inline pax_col_t raw_get_pixel(void const *buf, uint8_t bpp, int index) {
    uint8_t const  *buf_8bpp  = buf;
    uint16_t const *buf_16bpp = buf;
    uint32_t const *buf_32bpp = buf;
    switch (bpp) {
        case 1: return (buf_8bpp[index / 8] >> ((index % 8) * 1)) & 0x01;
        case 2: return (buf_8bpp[index / 4] >> ((index % 4) * 2)) & 0x03;
        case 4: return (buf_8bpp[index / 2] >> ((index % 2) * 4)) & 0x0f;
        case 8: return buf_8bpp[index];
        case 16: return buf_16bpp[index];
        case 24: return buf_8bpp[index * 3] | (buf_8bpp[index * 3 + 1] << 8) | (buf_8bpp[index * 3 + 2] << 16);
        case 32: return buf_32bpp[index];
        default: __builtin_unreachable();
    }
}

// Perform a buffer copying operation.
__attribute__((always_inline)) static inline void swr_blit_impl(
    pax_buf_t        *base,
    void const       *top,
    pax_vec2i         top_dims,
    pax_recti         base_pos,
    pax_orientation_t top_orientation,
    pax_vec2i         top_pos,
    bool              is_merge,
    bool              is_raw_buf,
    bool              is_pal_buf
) {
    // Clipping: dimensions of top buffer.
#if CONFIG_PAX_COMPILE_ORIENTATION
    if (top_orientation & 1) {
        // Flip X and Y before size check.
        if (base_pos.w > top_dims.y) {
            base_pos.w = top_dims.y;
        }
        if (base_pos.h > top_dims.x) {
            base_pos.h = top_dims.x;
        }
    } else
#endif
    {
        if (base_pos.w > top_dims.x) {
            base_pos.w = top_dims.x;
        }
        if (base_pos.h > top_dims.y) {
            base_pos.h = top_dims.y;
        }
    }

    // Determine copying parameters for top buffer.
#if CONFIG_PAX_COMPILE_ORIENTATION
    // clang-format off
    int dx = 0, dy = 0;
    bool swap = false;
    int top_dx, top_dy, top_index;
    pax_vec2i top_pos0 = top_pos;
    switch (top_orientation & 7) {
        case PAX_O_UPRIGHT:         top_pos.x =              top_pos0.x; top_pos.y =              top_pos0.y; break;
        case PAX_O_ROT_CCW:         top_pos.y =              top_pos0.y; top_pos.x = top_dims.x-1-top_pos0.x; break;
        case PAX_O_ROT_HALF:        top_pos.x = top_dims.x-1-top_pos0.x; top_pos.y = top_dims.y-1-top_pos0.y; break;
        case PAX_O_ROT_CW:          top_pos.y = top_dims.y-1-top_pos0.y; top_pos.x =              top_pos0.x; break;
        case PAX_O_FLIP_H:          top_pos.x = top_dims.x-1-top_pos0.x; top_pos.y =              top_pos0.y; break;
        case PAX_O_ROT_CCW_FLIP_H:  top_pos.y = top_dims.y-1-top_pos0.y; top_pos.x = top_dims.x-1-top_pos0.x; break;
        case PAX_O_ROT_HALF_FLIP_H: top_pos.x =              top_pos0.x; top_pos.y = top_dims.y-1-top_pos0.y; break;
        case PAX_O_ROT_CW_FLIP_H:   top_pos.y =              top_pos0.y; top_pos.x =              top_pos0.x; break;
        default: __builtin_unreachable();
    }
    switch (top_orientation & 7) {
        case PAX_O_UPRIGHT:         dx =  1; dy =  1; swap = false; break;
        case PAX_O_ROT_CCW:         dx =  1; dy = -1; swap = true;  break;
        case PAX_O_ROT_HALF:        dx = -1; dy = -1; swap = false; break;
        case PAX_O_ROT_CW:          dx = -1; dy =  1; swap = true;  break;
        case PAX_O_FLIP_H:          dx = -1; dy =  1; swap = false; break;
        case PAX_O_ROT_CCW_FLIP_H:  dx = -1; dy = -1; swap = true;  break;
        case PAX_O_ROT_HALF_FLIP_H: dx =  1; dy = -1; swap = false; break;
        case PAX_O_ROT_CW_FLIP_H:   dx =  1; dy =  1; swap = true;  break;
        default: __builtin_unreachable();
    }
    // clang-format on
    if (swap) {
        top_dx = top_dims.x * dx;
        top_dy = dy;
    } else {
        top_dx = dx;
        top_dy = top_dims.x * dy;
    }
    top_index = top_pos.x + top_pos.y * top_dims.x;
#else
    int top_dx    = 1;
    int top_dy    = top_dims.x;
    int top_index = top_pos.x + top_dims.x * top_pos.y;
#endif

    // Clipping: clip rect of bottom buffer.
    if (base_pos.x < base->clip.x) {
        top_index  += top_dx * (base->clip.x - base_pos.x);
        base_pos.w -= base->clip.x - base_pos.x;
        base_pos.x  = base->clip.x;
    }
    if (base_pos.x + base_pos.w > base->clip.x + base->clip.w) {
        base_pos.w = base->clip.x + base->clip.w - base_pos.x;
    }
    if (base_pos.y < base->clip.y) {
        top_index  += top_dy * (base->clip.y - base_pos.y);
        base_pos.h -= base->clip.y - base_pos.y;
        base_pos.y  = base->clip.y;
    }
    if (base_pos.y + base_pos.h > base->clip.y + base->clip.h) {
        base_pos.h = base->clip.y + base->clip.h - base_pos.y;
    }

    if (base_pos.h <= 0 || base_pos.w <= 0) {
        return;
    }

    // Determine copying parameters for bottom buffer.
    int base_dy     = base->width - base_pos.w;
    int base_index  = base_pos.x + base->width * base_pos.y;
    top_dy         -= base_pos.w * top_dx;
    for (int y = base_pos.y; y < base_pos.y + base_pos.h; y++) {
        for (int x = base_pos.x; x < base_pos.x + base_pos.w; x++) {
            if (is_merge) {
                pax_buf_t const *_top     = top;
                pax_col_t        base_col = base->buf2col(base, base->getter(base, base_index));
                pax_col_t        top_col  = _top->buf2col(_top, _top->getter(_top, top_index));
                base->setter(base, base->col2buf(base, pax_col_merge(base_col, top_col)), base_index);
            } else if (is_raw_buf) {
                pax_col_t col = raw_get_pixel(top, base->type_info.bpp, top_index);
                base->setter(base, col, base_index);
            } else if (is_pal_buf) {
                pax_buf_t const *_top = top;
                pax_col_t        col  = _top->getter(_top, top_index);
                base->setter(base, pax_closest_in_palette(base->palette, base->palette_size, col), base_index);
            } else {
                pax_buf_t const *_top = top;
                pax_col_t        col  = _top->buf2col(_top, _top->getter(_top, top_index));
                base->setter(base, base->col2buf(base, col), base_index);
            }
            base_index += 1;
            top_index  += top_dx;
        }
        base_index += base_dy;
        top_index  += top_dy;
    }
}

// Draw a sprite; like a blit, but use color blending if applicable.
void pax_swr_sprite(
    pax_buf_t *base, pax_buf_t const *top, pax_recti base_pos, pax_orientation_t top_orientation, pax_vec2i top_pos
) {
    swr_blit_impl(base, top, (pax_vec2i){top->width, top->height}, base_pos, top_orientation, top_pos, 1, 0, 0);
}

// Perform a buffer copying operation with a PAX buffer.
void pax_swr_blit(
    pax_buf_t *base, pax_buf_t const *top, pax_recti base_pos, pax_orientation_t top_orientation, pax_vec2i top_pos
) {
    if (top->type == base->type) {
        // Equal buffer types; no color conversion required.
        pax_swr_blit_raw(base, top->buf, (pax_vec2i){top->width, top->height}, base_pos, top_orientation, top_pos);
    } else if (
        base->type_info.fmt_type == PAX_BUF_SUBTYPE_PALETTE && top->type_info.fmt_type != PAX_BUF_SUBTYPE_PALETTE
    ) {
        // Bottom is palette, top is not; do palette special case.
        swr_blit_impl(base, top, (pax_vec2i){top->width, top->height}, base_pos, top_orientation, top_pos, 0, 0, 1);
    } else {
        // Different buffer types; color conversion required.
        swr_blit_impl(base, top, (pax_vec2i){top->width, top->height}, base_pos, top_orientation, top_pos, 0, 0, 0);
    }
}

// Perform a buffer copying operation with an unmanaged user buffer.
__attribute__((noinline)) void pax_swr_blit_raw(
    pax_buf_t        *base,
    void const       *top,
    pax_vec2i         top_dims,
    pax_recti         base_pos,
    pax_orientation_t top_orientation,
    pax_vec2i         top_pos
) {
    swr_blit_impl(base, top, top_dims, base_pos, top_orientation, top_pos, 0, 1, 0);
}

// Clipping routine for text characters.
// Returns `true` if the character should be drawn at all.
__attribute__((always_inline)) static inline bool
    blit_char_clip(pax_recti clip, pax_vec2i pos, int scale, pax_recti *dims_out, pax_text_rsdata_t rsdata) {
    pax_recti dims = {0, 0, rsdata.w * scale, rsdata.h * scale};

    // Offset to calculate clipping.
    dims.x += pos.x;
    dims.y += pos.y;

    // Actual clipping calculation.
    if (dims.x < clip.x) {
        dims.w -= clip.x - dims.x;
        dims.x  = clip.x;
    }
    if (dims.y < clip.y) {
        dims.h -= clip.y - dims.y;
        dims.y  = clip.y;
    }
    if (dims.x + dims.w > clip.x + clip.w) {
        dims.w = clip.x + clip.w - dims.x;
    }
    if (dims.y + dims.h > clip.y + clip.h) {
        dims.h = clip.y + clip.h - dims.y;
    }

    // Undo the offset.
    dims.x -= pos.x;
    dims.y -= pos.y;

    *dims_out = dims;
    return dims.w > 0 && dims.h > 0;
}

// Blit one or more characters of text in the bitmapped format.
__attribute__((always_inline)) static inline void pax_swr_blit_char_impl(
    pax_buf_t *buf, pax_col_t color, pax_vec2i pos, int scale, pax_text_rsdata_t rsdata, bool direct_set
) {
    // clang-format off
    int dx = 0, dy = 0;
    pax_recti effective_clip;
#if CONFIG_PAX_COMPILE_ORIENTATION
    effective_clip = pax_get_clip(buf);
    switch (buf->orientation) {
        case PAX_O_UPRIGHT:         dx =  1;          dy =  buf->width; break;
        case PAX_O_ROT_CCW:         dx = -buf->width; dy =  1;          break;
        case PAX_O_ROT_HALF:        dx = -1;          dy = -buf->width; break;
        case PAX_O_ROT_CW:          dx =  buf->width; dy = -1;          break;
        case PAX_O_FLIP_H:          dx = -1;          dy =  buf->width; break;
        case PAX_O_ROT_CCW_FLIP_H:  dx = -buf->width; dy = -1;          break;
        case PAX_O_ROT_HALF_FLIP_H: dx =  1;          dy = -buf->width; break;
        case PAX_O_ROT_CW_FLIP_H:   dx =  buf->width; dy =  1;          break;
        default: __builtin_unreachable();
    }
#else
    dx = 1;
    dy = buf->width;
    effective_clip = buf->clip;
#endif
    // clang-format on

    // Clip char.
    pax_recti dims;
    if (blit_char_clip(effective_clip, pos, scale, &dims, rsdata)) {
        // Calculate correct multiplier for alpha.
        uint8_t  bitmask   = (1 << rsdata.bpp) - 1;
        uint16_t alpha_mul = 0;
        if (!direct_set) {
            switch (rsdata.bpp) {
                case 1: alpha_mul = 0xff00; break;
                case 2: alpha_mul = 0x5500; break;
                case 4: alpha_mul = 0x1100; break;
                case 8: alpha_mul = 0x0100; break;
                default: __builtin_unreachable();
            }
            // Premultiply the color's alpha.
            alpha_mul  = alpha_mul * ((color >> 24) + (color >> 31)) >> 8;
            color     &= 0x00ffffff;
        } else {
            // Pre-convert the color.
            color = buf->col2buf(buf, color);
        }

        // Char is not (entirely) outside framebuffer.
#if CONFIG_PAX_COMPILE_ORIENTATION
        pos = pax_orient_det_vec2i(buf, pos);
#endif
        // Calculate drawing parameters.
        int     bits_dy     = rsdata.row_stride << 3;
        int     offset      = (pos.x + pos.y * buf->width) + (dims.x * dx + dims.y * dy);
        int32_t fract_scale = (1 << 20) / scale;

        // Actual blit loop.
        for (int y = dims.y; y < dims.y + dims.h; y++) {
            int bitmap_y = (y * fract_scale) >> 20;
            int bit_y    = bitmap_y * bits_dy;
            for (int x = dims.x; x < dims.x + dims.w; x++) {
                // Extract value from character bitmap.
                int     bitmap_x = (x * fract_scale) >> 20;
                int     bit      = bitmap_x * rsdata.bpp + bit_y;
                uint8_t value    = (rsdata.bitmap[bit >> 3] >> (bit & 7)) & bitmask;

                if (direct_set) {
                    // Directly set the pixel.
                    if (value) {
                        buf->setter(buf, color, offset);
                    }
                } else {
                    // Multiply value into 0-255 range.
                    value            = (value * alpha_mul) >> 8;
                    // Perform correct alpha-blending.
                    pax_col_t top    = color | (value << 24);
                    pax_col_t base   = buf->buf2col(buf, buf->getter(buf, offset));
                    pax_col_t merged = pax_col_merge(base, top);
                    buf->setter(buf, buf->col2buf(buf, merged), offset);
                }

                offset += dx;
            }
            offset += dy - dx * dims.w;
        }
    }
}

// Blit one or more characters of text in the bitmapped format.
__attribute__((noinline)) static void
    pax_swr_blit_char_direct_set(pax_buf_t *buf, pax_col_t color, pax_vec2i pos, int scale, pax_text_rsdata_t rsdata) {
    pax_swr_blit_char_impl(buf, color, pos, scale, rsdata, true);
}

// Blit one or more characters of text in the bitmapped format.
__attribute__((noinline)) static void
    pax_swr_blit_char_alpha_blend(pax_buf_t *buf, pax_col_t color, pax_vec2i pos, int scale, pax_text_rsdata_t rsdata) {
    pax_swr_blit_char_impl(buf, color, pos, scale, rsdata, false);
}

// Blit one or more characters of text in the bitmapped format.
void pax_swr_blit_char(pax_buf_t *buf, pax_col_t color, pax_vec2i pos, int scale, pax_text_rsdata_t rsdata) {
    if ((rsdata.bpp == 1 && color >> 24 == 255) || buf->type_info.fmt_type == PAX_BUF_SUBTYPE_PALETTE) {
        // If the BPP is 1 and the color is fully opaque OR the buffer is of palette type, no alpha blending happens.
        pax_swr_blit_char_direct_set(buf, color, pos, scale, rsdata);
    } else {
        // Otherwise, alpha blending is necessary.
        pax_swr_blit_char_alpha_blend(buf, color, pos, scale, rsdata);
    }
}


// Draw a string of text in the bitmapped format.
void pax_swr_text(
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
        .do_render   = true,
        .renderfuncs = &pax_render_funcs_soft,
        .buf         = buf,
        .color       = color,
        .font        = font,
        .font_size   = font_size,
#if CONFIG_PAX_COMPILE_MATRIX
        .matrix = matrix,
#endif
    };
    pax_internal_text_generic(&ctx, pos, text, text_len, cursorpos, halign, valign);
}


// Software rendering functions.
pax_render_funcs_t const pax_render_funcs_soft = {
    .background    = pax_swr_background,
    .unshaded_line = pax_swr_unshaded_line,
    .unshaded_rect = pax_swr_unshaded_rect,
    .unshaded_quad = pax_swr_unshaded_quad,
    .unshaded_tri  = pax_swr_unshaded_tri,
    .shaded_line   = pax_swr_shaded_line,
    .shaded_rect   = pax_swr_shaded_rect,
    .shaded_quad   = pax_swr_shaded_quad,
    .shaded_tri    = pax_swr_shaded_tri,
    .scaled_image  = pax_swr_scaled_image,
    .sprite        = pax_swr_sprite,
    .blit          = pax_swr_blit,
    .blit_raw      = pax_swr_blit_raw,
    .blit_char     = pax_swr_blit_char,
    .text          = pax_swr_text,
    .join          = NULL,
};

static pax_render_funcs_t const *init(void *ignored) {
    (void)ignored;
    return &pax_render_funcs_soft;
}

// Software rendering engine.
pax_render_engine_t const pax_render_engine_soft = {
    .init           = init,
    .implicit_dirty = true,
};
