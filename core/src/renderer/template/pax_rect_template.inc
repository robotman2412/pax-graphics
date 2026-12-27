
// SPDX-License-Identifier: MIT

#include "arith/pax_fixpt.h"
#include "pax_template_start.inc"



// Generic rectangle drawing code.
PAX_TEMPLATE_DECL void PAX_TEMPLATE_NAME(
    pax_buf_t *buf,
    pax_col_t  color,
    pax_rectf  shape
#if PAX_TEMPLATE_SHADED
    ,
    pax_shader_t const *shader
#endif
#if PAX_TEMPLATE_UV == 1
    ,
    pax_2vec2f uv
#elif PAX_TEMPLATE_UV == 2
    ,
    pax_4vec2f uv
#endif
#if PAX_TEMPLATE_INTERLACE
    ,
    bool odd_scanline
#endif
) {
    fixpt_t x      = FIXPT_F(shape.x);
    fixpt_t y      = FIXPT_F(shape.y);
    fixpt_t width  = FIXPT_F(shape.w);
    fixpt_t height = FIXPT_F(shape.h);
    if (fixpt_equal(width, FIXPT_0) || fixpt_equal(height, FIXPT_0)) {
        return;
    }

    PAX_TEMPLATE_CACHE_RANGE_SETTER

    fixpt_t clip_x      = FIXPT_I(buf->clip.x);
    fixpt_t clip_y      = FIXPT_I(buf->clip.y);
    fixpt_t clip_width  = FIXPT_I(buf->clip.w);
    fixpt_t clip_height = FIXPT_I(buf->clip.h);

#if PAX_TEMPLATE_UV == 1
    fixpt_t u0 = FIXPT_F(uv.x0);
    fixpt_t v0 = FIXPT_F(uv.y0);
    fixpt_t u1 = FIXPT_F(uv.x1);
    fixpt_t v1 = FIXPT_F(uv.y1);
#elif PAX_TEMPLATE_UV == 2
    fixpt_t u0 = FIXPT_F(uv.x0);
    fixpt_t v0 = FIXPT_F(uv.y0);
    fixpt_t u1 = FIXPT_F(uv.x1);
    fixpt_t v1 = FIXPT_F(uv.y1);
    fixpt_t u2 = FIXPT_F(uv.x2);
    fixpt_t v2 = FIXPT_F(uv.y2);
    fixpt_t u3 = FIXPT_F(uv.x3);
    fixpt_t v3 = FIXPT_F(uv.y3);
#endif

    // Absolute of width and height.
    if (fixpt_lesser(width, FIXPT_0)) {
        x     = fixpt_sat_add(x, width);
        width = fixpt_neg(width);
#if PAX_TEMPLATE_UV == 2
        PAX_SWAP(fixpt_t, u0, u1)
        PAX_SWAP(fixpt_t, v0, v1)
        PAX_SWAP(fixpt_t, u2, u3)
        PAX_SWAP(fixpt_t, v2, v3)
#elif PAX_TEMPLATE_UV == 1
        PAX_SWAP(fixpt_t, u0, u1)
#endif
    }
    if (fixpt_lesser(height, FIXPT_0)) {
        y      = fixpt_sat_add(y, height);
        height = fixpt_neg(height);
#if PAX_TEMPLATE_UV == 2
        PAX_SWAP(fixpt_t, u0, u3)
        PAX_SWAP(fixpt_t, v0, v3)
        PAX_SWAP(fixpt_t, u1, u2)
        PAX_SWAP(fixpt_t, v1, v2)
#elif PAX_TEMPLATE_UV == 1
        PAX_SWAP(fixpt_t, v0, v1)
#endif
    }

    {
        // Apply clip window.
        fixpt_t x_left   = fixpt_max(x, clip_x);
        fixpt_t x_right  = fixpt_min(fixpt_sat_add(x, width), fixpt_add(clip_x, clip_width));
        fixpt_t y_top    = fixpt_max(y, clip_y);
        fixpt_t y_bottom = fixpt_min(fixpt_sat_add(y, height), fixpt_add(clip_y, clip_height));

        // Round edges to the nearest contained pixel bounds.
        // Tie breaks downward (fixpt_round tie breaks upward).
        x_left   = fixpt_ceil(fixpt_sub(x_left, FIXPT_0p5));
        x_right  = fixpt_ceil(fixpt_sub(x_right, FIXPT_0p5));
        y_top    = fixpt_ceil(fixpt_sub(y_top, FIXPT_0p5));
        y_bottom = fixpt_ceil(fixpt_sub(y_bottom, FIXPT_0p5));
        if (fixpt_lesser_eq(x_right, x_left) || fixpt_lesser_eq(y_bottom, y_top)) {
            return;
        }

#if PAX_TEMPLATE_UV
        // Adjust UV coordinates.
        fixpt_t recip_width  = fixpt_div(FIXPT_1, width);
        fixpt_t recip_height = fixpt_div(FIXPT_1, height);
        fixpt_t frac_left    = fixpt_mul(fixpt_sub(fixpt_add(x_left, FIXPT_0p5), x), recip_width);
        fixpt_t frac_right   = fixpt_mul(fixpt_sub(fixpt_sub(x_right, FIXPT_0p5), x), recip_width);
        fixpt_t frac_top     = fixpt_mul(fixpt_sub(fixpt_add(y_top, FIXPT_0p5), y), recip_height);
        fixpt_t frac_bottom  = fixpt_mul(fixpt_sub(fixpt_sub(y_bottom, FIXPT_0p5), y), recip_height);
#endif
#if PAX_TEMPLATE_UV == 1
        fixpt_t new_u0 = fixpt_interp(u0, u1, frac_left);
        fixpt_t new_u1 = fixpt_interp(u0, u1, frac_right);
        fixpt_t new_v0 = fixpt_interp(v0, v1, frac_top);
        fixpt_t new_v1 = fixpt_interp(v0, v1, frac_bottom);
        u0             = new_u0;
        u1             = new_u1;
        v0             = new_v0;
        v1             = new_v1;
#elif PAX_TEMPLATE_UV == 2
        fixpt_t new_u0 = fixpt_interp(u0, u1, frac_left);
        fixpt_t new_v0 = fixpt_interp(v0, v1, frac_left);
        fixpt_t new_u1 = fixpt_interp(u0, u1, frac_right);
        fixpt_t new_v1 = fixpt_interp(v0, v1, frac_right);
        fixpt_t new_u3 = fixpt_interp(u3, u2, frac_left);
        fixpt_t new_v3 = fixpt_interp(v3, v2, frac_left);
        fixpt_t new_u2 = fixpt_interp(u3, u2, frac_right);
        fixpt_t new_v2 = fixpt_interp(v3, v2, frac_right);
        u0             = new_u0;
        v0             = new_v0;
        u1             = new_u1;
        v1             = new_v1;
        u3             = new_u3;
        v3             = new_v3;
        u2             = new_u2;
        v2             = new_v2;
        new_u0         = fixpt_interp(u0, u3, frac_top);
        new_v0         = fixpt_interp(v0, v3, frac_top);
        new_u3         = fixpt_interp(u0, u3, frac_bottom);
        new_v3         = fixpt_interp(v0, v3, frac_bottom);
        new_u1         = fixpt_interp(u1, u2, frac_top);
        new_v1         = fixpt_interp(v1, v2, frac_top);
        new_u2         = fixpt_interp(u1, u2, frac_bottom);
        new_v2         = fixpt_interp(v1, v2, frac_bottom);
        u0             = new_u0;
        v0             = new_v0;
        u1             = new_u1;
        v1             = new_v1;
        u3             = new_u3;
        v3             = new_v3;
        u2             = new_u2;
        v2             = new_v2;
#endif

        x      = x_left;
        width  = fixpt_sub(x_right, x_left);
        y      = y_top;
        height = fixpt_sub(y_bottom, y_top);
    }

    // UV deltas over drawn pixels.
#if PAX_TEMPLATE_UV
    fixpt_t recip_width  = fixpt_div(FIXPT_1, fixpt_max(FIXPT_1, fixpt_sub(width, FIXPT_1)));
    fixpt_t recip_height = fixpt_div(FIXPT_1, fixpt_max(FIXPT_1, fixpt_sub(height, FIXPT_1)));
#endif
#if PAX_TEMPLATE_UV == 1
    fixpt_t du = fixpt_mul(fixpt_sub(u1, u0), recip_width);
    fixpt_t dv = fixpt_mul(fixpt_sub(v1, v0), recip_height);
#elif PAX_TEMPLATE_UV == 2
    fixpt_t u0_u3_du = fixpt_mul(fixpt_sub(u3, u0), recip_height);
    fixpt_t v0_v3_dv = fixpt_mul(fixpt_sub(v3, v0), recip_height);
    fixpt_t u1_u2_du = fixpt_mul(fixpt_sub(u2, u1), recip_height);
    fixpt_t v1_v2_dv = fixpt_mul(fixpt_sub(v2, v1), recip_height);
#endif

    int i_x      = fixpt_to_int(x);
    int i_y      = fixpt_to_int(y);
    int i_width  = fixpt_to_int(width);
    int i_height = fixpt_to_int(height);
#if PAX_TEMPLATE_UV == 1
    fixpt_t u = u0;
    fixpt_t v = v0;
#elif PAX_TEMPLATE_UV == 2
    fixpt_t u_left  = u0;
    fixpt_t v_left  = v0;
    fixpt_t u_right = u1;
    fixpt_t v_right = v1;
#endif

#if PAX_TEMPLATE_INTERLACE
    if ((i_y & 1) != odd_scanline) {
        i_y++;
        i_height--;
    #if PAX_TEMPLATE_UV == 1
        v = fixpt_add(v, dv);
    #elif PAX_TEMPLATE_UV == 2
        u_left  = fixpt_add(u_left, u0_u3_du);
        v_left  = fixpt_add(v_left, v0_v3_dv);
        u_right = fixpt_add(u_right, u1_u2_du);
        v_right = fixpt_add(v_right, v1_v2_dv);
    #endif
    }
    #if PAX_TEMPLATE_UV == 1
    dv = fixpt_int_mul(dv, PAX_TEMPLATE_ROW_STRIDE);
    #elif PAX_TEMPLATE_UV == 2
    u0_u3_du = fixpt_int_mul(u0_u3_du, PAX_TEMPLATE_ROW_STRIDE);
    v0_v3_dv = fixpt_int_mul(v0_v3_dv, PAX_TEMPLATE_ROW_STRIDE);
    u1_u2_du = fixpt_int_mul(u1_u2_du, PAX_TEMPLATE_ROW_STRIDE);
    v1_v2_dv = fixpt_int_mul(v1_v2_dv, PAX_TEMPLATE_ROW_STRIDE);
    #endif
#endif

    int index   = i_x + i_y * buf->width;
    int delta_y = PAX_TEMPLATE_ROW_STRIDE * buf->width;
    for (int row = 0; row < i_height; row += PAX_TEMPLATE_ROW_STRIDE) {
#if PAX_TEMPLATE_UV == 1
        PAX_TEMPLATE_SET_RANGE(i_x, i_y + row, u, v, du, FIXPT_0, index, i_width)
        u = u0;
        v = fixpt_add(v, dv);
#elif PAX_TEMPLATE_UV == 2
        fixpt_t du = fixpt_mul(fixpt_sub(u_right, u_left), recip_width);
        fixpt_t dv = fixpt_mul(fixpt_sub(v_right, v_left), recip_width);
        PAX_TEMPLATE_SET_RANGE(i_x, i_y + row, u_left, v_left, du, dv, index, i_width)
        u_left  = fixpt_add(u_left, u0_u3_du);
        v_left  = fixpt_add(v_left, v0_v3_dv);
        u_right = fixpt_add(u_right, u1_u2_du);
        v_right = fixpt_add(v_right, v1_v2_dv);
#elif PAX_TEMPLATE_SHADED
        PAX_TEMPLATE_SET_RANGE(i_x, i_y + row, index, i_width)
#else
        PAX_TEMPLATE_SET_RANGE(index, i_width)
#endif
        index += delta_y;
    }
}



#include "pax_templatle_end.inc"
