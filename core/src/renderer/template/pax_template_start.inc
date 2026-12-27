
// SPDX-License-Identifier: MIT

#include "arith/pax_fixpt.h"
#include "pax_internal.h"
#include "pax_types.h"



// Dummy parameters to make clangd happy about viewing this file directly.
#if defined __CLANGD__ && !defined PAX_TEMPLATE_NAME
    #define PAX_TEMPLATE_DECL      static inline
    #define PAX_TEMPLATE_NAME      pax_template_decl
    #define PAX_TEMPLATE_INTERLACE true
    #define PAX_TEMPLATE_SHADED    true
    #define PAX_TEMPLATE_UV        0
#endif

#ifndef PAX_TEMPLATE_DECL
    #define PAX_TEMPLATE_DECL
#endif
#ifndef PAX_TEMPLATE_NAME
    #error Need PAX_TEMPLATE_NAME (identifier)
#endif
#ifndef PAX_TEMPLATE_INTERLACE
    #error Need PAX_TEMPLATE_INTERLACE (bool)
#endif
#ifndef PAX_TEMPLATE_SHADED
    #error Need PAX_TEMPLATE_SHADER (bool)
#endif
#if PAX_TEMPLATE_SHADED
    #ifndef PAX_TEMPLATE_UV
        #error Need PAX_TEMPLATE_UV (integer)
    #endif
#else
    #ifdef PAX_TEMPLATE_UV
        #undef PAX_TEMPLATE_UV
    #endif
    #define PAX_TEMPLATE_UV 0
#endif

#if PAX_TEMPLATE_INTERLACE
    #define PAX_TEMPLATE_ROW_STRIDE 2
#else
    #define PAX_TEMPLATE_ROW_STRIDE 1
#endif

#if PAX_TEMPLATE_SHADED
    #define PAX_TEMPLATE_CACHE_SETTER                                                                                  \
        pax_shader_ctx_t const shader_ctx = pax_get_shader_ctx(buf, color, shader);                                    \
        if (shader_ctx.skip)                                                                                           \
            return;                                                                                                    \
        pax_col_conv_t const buf2col                                                                                   \
            = buf->type_info.fmt_type == PAX_BUF_SUBTYPE_PALETTE ? pax_col_conv_dummy : buf->buf2col;                  \
        pax_index_setter_t const setter = pax_get_setter(buf, &color, shader);                                         \
        if (!setter)                                                                                                   \
            return;                                                                                                    \
        pax_index_getter_t const buf_getter = buf->getter;

    #define PAX_TEMPLATE_CACHE_RANGE_SETTER PAX_TEMPLATE_CACHE_SETTER

    #define PAX_TEMPLATE_SET_PIXEL(x, y, u, v, index)                                                                  \
        setter(                                                                                                        \
            buf,                                                                                                       \
            (shader_ctx.callback)(                                                                                     \
                color,                                                                                                 \
                shader_ctx.do_getter ? buf2col(buf, buf_getter(buf, index)) : 0,                                       \
                x,                                                                                                     \
                y,                                                                                                     \
                fixpt_to_float(u),                                                                                     \
                fixpt_to_float(v),                                                                                     \
                shader_ctx.callback_args                                                                               \
            ),                                                                                                         \
            index                                                                                                      \
        );


    #if PAX_TEMPLATE_UV
        #define PAX_TEMPLATE_SET_RANGE(x, y, u, v, du, dv, index, amount)                                              \
            {                                                                                                          \
                fixpt_t _u_      = (u);                                                                                \
                fixpt_t _v_      = (v);                                                                                \
                fixpt_t _du_     = (du);                                                                               \
                fixpt_t _dv_     = (dv);                                                                               \
                int     _x_      = (x);                                                                                \
                int     _y_      = (y);                                                                                \
                int     _index_  = (index);                                                                            \
                int     _amount_ = (amount);                                                                           \
                for (int _i_ = 0; _i_ < _amount_; _i_++) {                                                             \
                    PAX_TEMPLATE_SET_PIXEL(_x_ + _i_, _y_, _u_, _v_, _index_ + _i_)                                    \
                    _u_ = fixpt_add(_u_, _du_);                                                                        \
                    _v_ = fixpt_add(_v_, _dv_);                                                                        \
                }                                                                                                      \
            }
    #else
        #define PAX_TEMPLATE_SET_RANGE(x, y, index, amount)                                                            \
            {                                                                                                          \
                int _x_      = (x);                                                                                    \
                int _y_      = (y);                                                                                    \
                int _index_  = (index);                                                                                \
                int _amount_ = (amount);                                                                               \
                for (int _i_ = 0; _i_ < _amount_; _i_++) {                                                             \
                    PAX_TEMPLATE_SET_PIXEL(_x_ + _i_, _y_, FIXPT_0, FIXPT_0, _index_ + _i_)                            \
                }                                                                                                      \
            }
    #endif

#else
    #define PAX_TEMPLATE_CACHE_SETTER                                                                                  \
        pax_index_setter_t setter = pax_get_setter(buf, &color, NULL);                                                 \
        if (!setter)                                                                                                   \
            return;

    #define PAX_TEMPLATE_CACHE_RANGE_SETTER                                                                            \
        pax_range_setter_t setter = pax_get_range_setter(buf, &color);                                                 \
        if (!setter)                                                                                                   \
            return;

    #define PAX_TEMPLATE_SET_PIXEL(index) setter(buf, color, index);

    #define PAX_TEMPLATE_SET_RANGE(index, amount) setter(buf, color, index, amount);

#endif
