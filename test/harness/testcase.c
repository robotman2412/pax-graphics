// SPDX-License-Identifier: MIT

#include "testcase.h"

#include "pax_fonts.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef PAX_TEST_ASAN
    #include <sanitizer/asan_interface.h>
#endif

// The library's optional font index is disabled in the default build.
pax_font_t const *const test_fonts[] = {
    pax_font_sky,
    pax_font_sky_mono,
    pax_font_marker,
    pax_font_saira_condensed,
    pax_font_saira_regular,
};
size_t const test_font_count = sizeof(test_fonts) / sizeof(test_fonts[0]);

static char const *const formats[] = {
#define PAX_DEF_BUF_TYPE(bpp, name) [name] = #name,
#include "helpers/pax_buf_type.inc"
};

#if CONFIG_PAX_COMPILE_ORIENTATION
static char const *const orientations[] = {
    [PAX_O_UPRIGHT]         = "PAX_O_UPRIGHT",
    [PAX_O_ROT_CCW]         = "PAX_O_ROT_CCW",
    [PAX_O_ROT_HALF]        = "PAX_O_ROT_HALF",
    [PAX_O_ROT_CW]          = "PAX_O_ROT_CW",
    [PAX_O_FLIP_H]          = "PAX_O_FLIP_H",
    [PAX_O_ROT_CCW_FLIP_H]  = "PAX_O_ROT_CCW_FLIP_H",
    [PAX_O_ROT_HALF_FLIP_H] = "PAX_O_ROT_HALF_FLIP_H",
    [PAX_O_ROT_CW_FLIP_H]   = "PAX_O_ROT_CW_FLIP_H",
};
#endif

void test_failure_message(char const *file, int line, char const *code, char const *fmt, ...) {
    fflush(stdout);
    fprintf(stderr, "%s:%d: ", file, line);
    if (code) {
        fprintf(stderr, "assertion %s failed", code);
    } else {
        fprintf(stderr, "testcase failed");
    }
    if (strlen(fmt) != 0) {
        fprintf(stderr, ": ");
        va_list l;
        va_start(l, fmt);
        vfprintf(stderr, fmt, l);
        va_end(l);
    }
    fprintf(stderr, "\n");
}

void test_failure_context(char const *fmt, ...) {
    fflush(stdout);
    fprintf(stderr, "  context: ");
    va_list l;
    va_start(l, fmt);
    vfprintf(stderr, fmt, l);
    va_end(l);
    fprintf(stderr, "\n");
}

static bool contains_pixel(pax_recti rect, pax_vec2i pixel) {
    return pixel.x >= rect.x && (int64_t)pixel.x - rect.x < rect.w && pixel.y >= rect.y
           && (int64_t)pixel.y - rect.y < rect.h;
}

static pax_col_t diagnostic_pixel(pax_buf_t const *buf, pax_recti clip, pax_recti dirty, int x, int y) {
    bool const in_clip  = contains_pixel(clip, (pax_vec2i){x, y});
    bool const in_dirty = contains_pixel(dirty, pax_orient_det_vec2i(buf, (pax_vec2i){x, y}));
    bool const drawn    = pax_get_pixel_raw(buf, x, y) != 0;
    if (drawn && !in_clip)
        return 0xffff0000u;
    if (drawn && !in_dirty)
        return 0xffffa500u;
    if (in_dirty && !in_clip)
        return 0xff800080u;
    if (in_dirty)
        return 0xff00ff00u;
    if (in_clip)
        return 0xff0000ffu;
    return 0xff000000u;
}

static bool save_pam(pax_buf_t const *buf, char const *path, bool diagnostic) {
    pax_join();
    FILE *file = fopen(path, "wb");
    if (!file) {
        test_failure_context("could not open %s: %s", path, strerror(errno));
        return false;
    }

    pax_vec2i const dims  = pax_buf_get_dims(buf);
    pax_recti const clip  = pax_get_clip(buf);
    pax_recti const dirty = pax_get_dirty(buf);
    fprintf(file, "P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n", dims.x, dims.y);
    for (int y = 0; y < dims.y && !ferror(file); y++) {
        for (int x = 0; x < dims.x; x++) {
            pax_col_t const pixel = diagnostic ? diagnostic_pixel(buf, clip, dirty, x, y) : pax_get_pixel(buf, x, y);
            unsigned char const rgba[] = {
                (unsigned char)(pixel >> 16),
                (unsigned char)(pixel >> 8),
                (unsigned char)pixel,
                (unsigned char)(pixel >> 24),
            };
            if (fwrite(rgba, 1, sizeof(rgba), file) != sizeof(rgba)) {
                break;
            }
        }
    }
    bool const write_ok = !ferror(file);
    bool const close_ok = fclose(file) == 0;
    if (!write_ok || !close_ok) {
        test_failure_context("could not write %s", path);
        return false;
    }
    return true;
}

bool test_save_framebuffer(pax_buf_t const *buf, char const *path) {
    return save_pam(buf, path, false);
}

bool test_save_clip_dirty(pax_buf_t const *buf, char const *path) {
    return save_pam(buf, path, true);
}

void test_save_snapshot(pax_buf_t const *buf, char const *test_name, char const *label) {
    char            stem[256];
    char            path[sizeof(stem) + sizeof("-framebuffer.pam")];
    pax_vec2i const dims        = pax_buf_get_dims_raw(buf);
    char const     *orientation = "PAX_O_UPRIGHT";
#if CONFIG_PAX_COMPILE_ORIENTATION
    orientation = orientations[pax_buf_get_orientation(buf)];
#endif
    int const length = snprintf(
        stem,
        sizeof(stem),
        "%s-%s-%s-%dx%d-%s-%s",
        test_name,
        orientation,
        formats[pax_buf_get_type(buf)],
        dims.x,
        dims.y,
        buf->reverse_endianness ? "reversed" : "native",
        label
    );
    if (length < 0 || (size_t)length >= sizeof(stem)) {
        test_failure_context("snapshot name for %s is too long", test_name);
        return;
    }

    snprintf(path, sizeof(path), "%s-framebuffer.pam", stem);
    if (test_save_framebuffer(buf, path)) {
        test_failure_context("saved %s", path);
    }
    snprintf(path, sizeof(path), "%s-clip-dirty.pam", stem);
    if (test_save_clip_dirty(buf, path)) {
        test_failure_context("saved %s", path);
    }
}

pax_recti test_ink_bounds(pax_buf_t const *gfx, pax_recti area, pax_col_t mask) {
    pax_join();
    int left   = area.x + area.w;
    int top    = area.y + area.h;
    int right  = area.x;
    int bottom = area.y;
    for (int y = area.y; y < area.y + area.h; y++) {
        for (int x = area.x; x < area.x + area.w; x++) {
            if (pax_get_pixel(gfx, x, y) & mask) {
                if (x < left) {
                    left = x;
                }
                if (y < top) {
                    top = y;
                }
                if (x >= right) {
                    right = x + 1;
                }
                bottom = y + 1;
            }
        }
    }
    if (left >= right) {
        return (pax_recti){0};
    }
    return (pax_recti){left, top, right - left, bottom - top};
}

int test_clip_spillage(pax_buf_t const *buf, pax_recti rect) {
    static char const *const directions[3][3] = {
        {"northwest", "north", "northeast"},
        {"west", NULL, "east"},
        {"southwest", "south", "southeast"},
    };
    bool reported[3][3] = {0};
    bool failed         = false;

    pax_join();
    // Both the dimensions and pixel reads use logical framebuffer coordinates.
    pax_vec2i const           dims   = pax_buf_get_dims(buf);
    pax_buf_type_info_t const info   = pax_buf_type_info(pax_buf_get_type(buf));
    pax_col_t const           mask   = info.a ? 0xffffffffu : 0x00ffffffu;
    int64_t const             right  = (int64_t)rect.x + rect.w;
    int64_t const             bottom = (int64_t)rect.y + rect.h;

    for (int y = 0; y < dims.y; y++) {
        int const row = y < rect.y ? 0 : (y < bottom ? 1 : 2);
        for (int x = 0; x < dims.x; x++) {
            int const   column    = x < rect.x ? 0 : (x < right ? 1 : 2);
            char const *direction = directions[row][column];
            if (direction && !reported[row][column] && (pax_get_pixel(buf, x, y) & mask)) {
                if (!failed) {
                    test_failure_message(
                        __FILE_NAME__,
                        __LINE__,
                        NULL,
                        "overdraw outside rectangle (%d, %d) size (%d, %d)",
                        rect.x,
                        rect.y,
                        rect.w,
                        rect.h
                    );
                    failed = true;
                }
                test_failure_context("%s overdraw at logical pixel (%d, %d)", direction, x, y);
                reported[row][column] = true;
            }
        }
    }
    return failed ? 1 : 0;
}

static int find_name(char const *value, char const *const *names, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        if (strcmp(value, names[i]) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static bool parse_size(char const *value, int *width, int *height) {
    char *end;
    errno  = 0;
    long w = strtol(value, &end, 10);
    if (errno || w <= 0 || w > INT_MAX || *end != 'x') {
        return false;
    }

    long h = strtol(end + 1, &end, 10);
    if (errno || h <= 0 || h > INT_MAX || *end || w > INT_MAX / h) {
        return false;
    }

    *width  = (int)w;
    *height = (int)h;
    return true;
}

static bool check_guard(unsigned char const *guard, size_t size, unsigned char pattern, char const *side) {
    for (size_t i = 0; i < size; ++i) {
        if (guard[i] != pattern) {
            fprintf(stderr, "Framebuffer guard %s pixel storage changed at guard byte %zu\n", side, i);
            return false;
        }
    }
    return true;
}

int test_wrapper(int argc, char **argv, int (*test)(pax_buf_t *)) {
    static pax_col_t const palette[] = {0, 0xffffffffu};
    pax_buf_type_t         format    = PAX_BUF_32_8888ARGB;
    int                    width     = 64;
    int                    height    = 64;
    bool                   reversed  = false;
#if CONFIG_PAX_COMPILE_ORIENTATION
    pax_orientation_t orientation = PAX_O_UPRIGHT;
#endif

    for (int i = 1; i < argc; i += 2) {
        char const *option = argv[i];
        if (i + 1 == argc) {
            fprintf(stderr, "Missing value for %s\n", option);
            TEST_FAIL();
        }
        char const *value = argv[i + 1];
        if (strcmp(option, "--pixfmt") == 0) {
            int index = find_name(value, formats, sizeof(formats) / sizeof(*formats));
            if (index >= 0) {
                format = (pax_buf_type_t)index;
                continue;
            }
        } else if (strcmp(option, "--size") == 0) {
            if (parse_size(value, &width, &height)) {
                continue;
            }
        } else if (strcmp(option, "--orientation") == 0) {
#if CONFIG_PAX_COMPILE_ORIENTATION
            int index = find_name(value, orientations, sizeof(orientations) / sizeof(*orientations));
            if (index >= 0) {
                orientation = (pax_orientation_t)index;
                continue;
            }
#else
            fprintf(stderr, "Orientation support is disabled in this build\n");
            TEST_FAIL();
#endif
        } else if (strcmp(option, "--endian") == 0) {
            if (strcmp(value, "native") == 0 || strcmp(value, "little") == 0 || strcmp(value, "big") == 0) {
                reversed = PAX_ENDIAN == PAX_LITTLE_ENDIAN ? strcmp(value, "big") == 0 : strcmp(value, "little") == 0;
                continue;
            }
        }
        fprintf(stderr, "Invalid framebuffer argument: %s %s\n", option, value);
        TEST_FAIL();
    }

    // Keep pixel storage aligned for PAX's typed accesses and ASan shadow memory.
    size_t const pixel_count = (size_t)width * (size_t)height;
    if (pixel_count > (SIZE_MAX - 7) / pax_buf_type_info(format).bpp) {
        fprintf(stderr, "Framebuffer size overflows\n");
        TEST_FAIL();
    }
    size_t const pixel_size = pax_buf_calc_size_dynamic(width, height, format);
    size_t const guard_size = 1024 + pixel_size;
    if (pixel_size > SIZE_MAX - 3 * guard_size) {
        fprintf(stderr, "Guarded framebuffer size overflows\n");
        TEST_FAIL();
    }

    // Keep the end of the trailing guard aligned for ASan's shadow memory.
    size_t const   trailing_size   = guard_size + (guard_size - pixel_size % guard_size) % guard_size;
    size_t const   allocation_size = guard_size + pixel_size + trailing_size;
    unsigned char *allocation      = malloc(allocation_size);
    if (!allocation) {
        fprintf(stderr, "Could not allocate guarded framebuffer\n");
        TEST_FAIL();
    }
    unsigned char *pixels         = allocation + guard_size;
    unsigned char *trailing_guard = pixels + pixel_size;
    memset(allocation, 0xa5, guard_size);
    memset(pixels, 0, pixel_size);
    memset(trailing_guard, 0x5a, trailing_size);
#ifdef PAX_TEST_ASAN
    __asan_poison_memory_region(allocation, guard_size);
    __asan_poison_memory_region(trailing_guard, trailing_size);
#endif

    pax_buf_t buffer;
    if (!pax_buf_init(&buffer, pixels, width, height, format)) {
        fprintf(stderr, "Could not initialize framebuffer\n");
        free(allocation);
        TEST_FAIL();
    }
    if (pax_buf_type_info(format).fmt_type == PAX_BUF_SUBTYPE_PALETTE) {
        pax_buf_set_palette_rom(&buffer, palette, sizeof(palette) / sizeof(palette[0]));
    }
    pax_buf_reversed(&buffer, reversed);
#if CONFIG_PAX_COMPILE_ORIENTATION
    pax_buf_set_orientation(&buffer, orientation);
#endif

    int test_result = test(&buffer);
    pax_join();
#ifdef PAX_TEST_ASAN
    __asan_unpoison_memory_region(allocation, allocation_size);
#endif
    bool leading_ok  = check_guard(allocation, guard_size, 0xa5, "before");
    bool trailing_ok = check_guard(trailing_guard, trailing_size, 0x5a, "after");
    if ((test_result != 0 && test_result != 99) || !leading_ok || !trailing_ok) {
        char const *name = strrchr(argv[0], '/');
        test_save_snapshot(&buffer, name ? name + 1 : argv[0], "final");
    }
    pax_buf_destroy(&buffer);
    free(allocation);
    TEST_RETRHOW(test_result);
    TEST_ASSERT(leading_ok);
    TEST_ASSERT(trailing_ok);
    TEST_OK();
}
