// SPDX-License-Identifier: MIT

// Index and range setters, at every bit depth: a range changes exactly its own pixels, and nothing past the buffer.

#include "pax_gfx.h"
#include "pax_internal.h"
#include "testcase.h"

#include <string.h>

#define WIDTH 24
#define GUARD 16

typedef struct {
    pax_buf_type_t type;
    int            bpp;
    bool           reversed;
    char const    *name;
} setter_case_t;

static setter_case_t const cases[] = {
    {PAX_BUF_1_GREY, 1, false, "1 bpp"},
    {PAX_BUF_2_GREY, 2, false, "2 bpp"},
    {PAX_BUF_4_GREY, 4, false, "4 bpp"},
    {PAX_BUF_8_GREY, 8, false, "8 bpp"},
    {PAX_BUF_16_565RGB, 16, false, "16 bpp"},
    {PAX_BUF_16_565RGB, 16, true, "16 bpp, reversed"},
    {PAX_BUF_24_888RGB, 24, false, "24 bpp"},
    {PAX_BUF_24_888RGB, 24, true, "24 bpp, reversed"},
    {PAX_BUF_32_8888ARGB, 32, false, "32 bpp"},
    {PAX_BUF_32_8888ARGB, 32, true, "32 bpp, reversed"},
};

static pax_col_t value_mask(int bpp) {
    return bpp >= 32 ? 0xffffffff : (1u << bpp) - 1;
}

// A different raw value for every pixel, and never the fill color.
static pax_col_t pattern(int bpp, int i) {
    pax_col_t value = (pax_col_t)(i + 1) * 0x9E3779B1u;
    if (bpp < 8) {
        value = (pax_col_t)(i % ((1 << bpp) - 1));
    }
    return value & value_mask(bpp);
}

static pax_col_t fill_color(int bpp) {
    return value_mask(bpp);
}

// `offset`: bytes from a 4-byte boundary to the start of the pixels.
static int check_case(setter_case_t const *c, int offset) {
    size_t    size = pax_buf_calc_size_dynamic(WIDTH, 1, c->type);
    uint8_t   mem_raw[WIDTH * 4 + GUARD + 4] __attribute__((aligned(4)));
    uint8_t  *mem = mem_raw + offset;
    uint8_t   guard[GUARD];
    pax_buf_t buf;
    memset(guard, 0xA5, GUARD);
    TEST_ASSERT(size + GUARD + offset <= sizeof(mem_raw));
    TEST_ASSERT(pax_buf_init(&buf, mem, WIDTH, 1, c->type));
    pax_buf_reversed(&buf, c->reversed);
    pax_col_t const color = fill_color(c->bpp);

    for (int index = 0; index < WIDTH; index++) {
        for (int count = 0; index + count <= WIDTH; count++) {
            memset(mem + size, 0xA5, GUARD);
            for (int i = 0; i < WIDTH; i++) {
                buf.setter(&buf, pattern(c->bpp, i), i);
            }
            buf.range_setter(&buf, color, index, count);
            for (int i = 0; i < WIDTH; i++) {
                pax_col_t expected = i >= index && i < index + count ? color : pattern(c->bpp, i);
                pax_col_t actual   = buf.getter(&buf, i);
                TEST_ASSERT(
                    actual == expected,
                    "%s at offset %d: range %d+%d, pixel %d is 0x%08x, expected 0x%08x",
                    c->name,
                    offset,
                    index,
                    count,
                    i,
                    (unsigned)actual,
                    (unsigned)expected
                );
            }
            TEST_ASSERT(memcmp(mem + size, guard, GUARD) == 0, "%s at offset %d: range %d+%d wrote past the buffer", c->name, offset, index, count);
        }
    }

    // A value with bits above the bit depth only changes its own pixel.
    for (int i = 0; i < WIDTH; i++) {
        buf.setter(&buf, pattern(c->bpp, i), i);
    }
    buf.setter(&buf, 0xffffffff, 5);
    for (int i = 0; i < WIDTH; i++) {
        pax_col_t expected = i == 5 ? value_mask(c->bpp) : pattern(c->bpp, i);
        TEST_ASSERT(buf.getter(&buf, i) == expected, "%s: index setter with a wide value changed pixel %d", c->name, i);
    }

    pax_buf_destroy(&buf);
    TEST_OK();
}

static int test_setters(pax_buf_t *gfx) {
    (void)gfx;
    int failed = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        // Every start a buffer of this type may have: 16 and 32 bpp pixels need their natural alignment.
        int align = cases[i].bpp == 16 ? 2 : cases[i].bpp == 32 ? 4 : 1;
        for (int offset = 0; offset < 4; offset += align) {
            printf("%s at offset %d\n", cases[i].name, offset);
            if (check_case(&cases[i], offset)) {
                failed++;
            }
        }
    }
    if (failed) {
        TEST_FAIL("%d buffer type and alignment combinations failed", failed);
    }
    TEST_OK();
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, test_setters);
}
