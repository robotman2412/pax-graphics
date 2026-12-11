
// SPDX-FileCopyrightText: 2026 Julian Scheffers <julian@scheffers.net>
// SPDX-FileType: SOURCE
// SPDX-License-Identifier: MIT

#pragma once

#include "pax_gfx.h"



#ifdef __GNUC__
    #pragma GCC diagnostic ignored "-Wformat-zero-length"
#endif

#ifndef __FILE_NAME__
    #define __FILE_NAME__ __FILE__
#endif

void test_failure_message(char const *file, int line, char const *code, char const *fmt, ...)
    __attribute__((format(printf, 4, 5)));
void test_failure_context(char const *fmt, ...) __attribute__((format(printf, 1, 2)));



#define TEST__FORMAT_IF_PRESENT(first, ...)     first
#define TEST__FORMATARGS_IF_PRESENT(first, ...) __VA_OPT__(, ) __VA_ARGS__

#define TEST_RETRHOW(expr)                                                                                             \
    do {                                                                                                               \
        int test_rethrow_rc_ = (expr);                                                                                 \
        if (test_rethrow_rc_) {                                                                                        \
            return test_rethrow_rc_;                                                                                   \
        }                                                                                                              \
    } while (0)

#define TEST_OK()                                                                                                      \
    do {                                                                                                               \
        return 0;                                                                                                      \
    } while (0)

#define TEST_SKIPPED()                                                                                                 \
    do {                                                                                                               \
        return 99;                                                                                                     \
    } while (0)

#define TEST_FAIL(...)                                                                                                 \
    do {                                                                                                               \
        test_failure_message(__FILE_NAME__, __LINE__, (char const *)0, "" __VA_ARGS__);                                \
        return 1;                                                                                                      \
    } while (0)

#define TEST_ASSERT(expr, ...)                                                                                         \
    do {                                                                                                               \
        __auto_type test_assert_rc_ = (expr);                                                                          \
        if (!test_assert_rc_) {                                                                                        \
            test_failure_message(__FILE_NAME__, __LINE__, #expr, "" __VA_ARGS__);                                      \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

#define TEST_COMPARE_(lhs_, compar, rhs_, fmt_cast, fmt_spec, fmt_spec_alt, ...)                                       \
    do {                                                                                                               \
        __auto_type test_compare_lhs_ = (lhs_);                                                                        \
        __auto_type test_compare_rhs_ = (rhs_);                                                                        \
        if (!(test_compare_lhs_ compar test_compare_rhs_)) {                                                           \
            test_failure_message(__FILE_NAME__, __LINE__, #lhs_ " " #compar " " #rhs_, "" __VA_ARGS__);                \
            test_failure_context(                                                                                      \
                "%s: " fmt_spec " (" fmt_spec_alt ")",                                                                 \
                #lhs_,                                                                                                 \
                fmt_cast test_compare_lhs_,                                                                            \
                fmt_cast test_compare_lhs_                                                                             \
            );                                                                                                         \
            test_failure_context(                                                                                      \
                "%s: " fmt_spec " (" fmt_spec_alt ")",                                                                 \
                #rhs_,                                                                                                 \
                fmt_cast test_compare_rhs_,                                                                            \
                fmt_cast test_compare_rhs_                                                                             \
            );                                                                                                         \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

#define TEST_COMPARE_FLOAT(lhs_, compar, rhs_, ...)                                                                    \
    TEST_COMPARE_(lhs_, compar, rhs_, (double), "%lf", "%le" __VA_OPT__(, ) __VA_ARGS__)

#define TEST_COMPARE_INT(lhs_, compar, rhs_, ...)                                                                      \
    TEST_COMPARE_(lhs_, compar, rhs_, (long long), "%lld", "0x%llx" __VA_OPT__(, ) __VA_ARGS__)

#define TEST_COMPARE_UINT(lhs_, compar, rhs_, ...)                                                                     \
    TEST_COMPARE_(lhs_, compar, rhs_, (unsigned long long), "%llu", "0x%llx" __VA_OPT__(, ) __VA_ARGS__)

#define TEST_EXPECT_BOOL(lhs_, rhs_, ...) TEST_COMPARE_(lhs_, ==, rhs_, (_Bool), "%d", "%d" __VA_OPT__(, ) __VA_ARGS__)

#define TEST_EXPECT_FLOAT(lhs_, rhs_, ...)                                                                             \
    TEST_COMPARE_(lhs_, ==, rhs_, (long long), "%lf", "%le" __VA_OPT__(, ) __VA_ARGS__)

#define TEST_EXPECT_INT(lhs_, rhs_, ...)                                                                               \
    TEST_COMPARE_(lhs_, ==, rhs_, (long long), "%lld", "0x%llx" __VA_OPT__(, ) __VA_ARGS__)

#define TEST_EXPECT_UINT(lhs_, rhs_, ...)                                                                              \
    TEST_COMPARE_(lhs_, ==, rhs_, (unsigned long long), "%llu", "0x%llx" __VA_OPT__(, ) __VA_ARGS__)

#define TEST_EXPECT_STR(lhs_, rhs_, ...)                                                                               \
    do {                                                                                                               \
        extern int  strcmp(char const *, char const *);                                                                \
        __auto_type text_expect_str_lhs_ = (lhs_);                                                                     \
        __auto_type text_expect_str_rhs_ = (rhs_);                                                                     \
        int         test_expect_str_rc_  = strcmp(text_expect_str_lhs_, text_expect_str_rhs_);                         \
        if (test_expect_str_rc_ != 0) {                                                                                \
            test_failure_message(__FILE_NAME__, __LINE__, "strcmp(" #lhs_ ", " #rhs_ ") == 0", "" __VA_ARGS__);        \
            test_failure_context(#lhs_ ": %s", text_expect_str_lhs_);                                                  \
            test_failure_context(#rhs_ ": %s", text_expect_str_rhs_);                                                  \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

#define TEST_EXPECT_STR_L(lhs_, lhs_len_, rhs_, rhs_len_, ...)                                                         \
    do {                                                                                                               \
        extern int  memcmp(void const *, void const *, unsigned long);                                                 \
        __auto_type test_expect_str_l_lhs_     = (lhs_);                                                               \
        __auto_type test_expect_str_l_lhs_len_ = (lhs_len_);                                                           \
        __auto_type test_expect_str_l_rhs_     = (rhs_);                                                               \
        __auto_type test_expect_str_l_rhs_len_ = (rhs_len_);                                                           \
        if (test_expect_str_l_lhs_len_ != test_expect_str_l_rhs_len_                                                   \
            || memcmp(test_expect_str_l_lhs_, test_expect_str_l_rhs_, test_expect_str_l_lhs_len_) != 0) {              \
            test_failure_message(                                                                                      \
                __FILE_NAME__,                                                                                         \
                __LINE__,                                                                                              \
                #lhs_len_ " == " #rhs_len_ " && memcmp(" #lhs_ ", " #rhs_ ", " #lhs_len_ ") == 0",                     \
                "" __VA_ARGS__                                                                                         \
            );                                                                                                         \
            test_failure_context(#lhs_ ": %.*s", (int)test_expect_str_l_lhs_len_, test_expect_str_l_lhs_);             \
            test_failure_context(#rhs_ ": %.*s", (int)test_expect_str_l_rhs_len_, test_expect_str_l_rhs_);             \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

#define TEST_EXPECT_VEC2I(lhs_, rhs_, ...)                                                                             \
    do {                                                                                                               \
        pax_vec2i lhs = (pax_vec2i)(lhs_);                                                                             \
        pax_vec2i rhs = (pax_vec2i)(rhs_);                                                                             \
        if (lhs.x != rhs.x || lhs.y != rhs.y) {                                                                        \
            test_failure_message(__FILE_NAME__, __LINE__, #lhs_ " == " #rhs_, "" __VA_ARGS__);                         \
            test_failure_context(#lhs_ ": (%d, %d)", lhs.x, lhs.y);                                                    \
            test_failure_context(#rhs_ ": (%d, %d)", rhs.x, rhs.y);                                                    \
        }                                                                                                              \
    } while (0)

#define TEST_EXPECT_RECTI(lhs_, rhs_, ...)                                                                             \
    do {                                                                                                               \
        pax_recti lhs   = (pax_recti)(lhs_);                                                                           \
        bool      z_lhs = (lhs.w == 0 || lhs.h == 0);                                                                  \
        pax_recti rhs   = (pax_recti)(rhs_);                                                                           \
        bool      z_rhs = (rhs.w == 0 || rhs.h == 0);                                                                  \
        bool      bad   = false;                                                                                       \
        if (z_lhs) {                                                                                                   \
            TEST_EXPECT_INT(lhs.w, 0, "h=0 must imply w=0");                                                           \
            TEST_EXPECT_INT(lhs.h, 0, "w=0 must imply h=0");                                                           \
            bad = true;                                                                                                \
        }                                                                                                              \
        if (z_rhs) {                                                                                                   \
            TEST_EXPECT_INT(rhs.w, 0, "h=0 must imply w=0");                                                           \
            TEST_EXPECT_INT(rhs.h, 0, "w=0 must imply h=0");                                                           \
            bad = true;                                                                                                \
        }                                                                                                              \
        if (z_lhs != z_rhs || (!z_lhs && (lhs.w != rhs.w || lhs.h != rhs.h || lhs.x != rhs.x || lhs.y != rhs.y))) {    \
            test_failure_message(__FILE_NAME__, __LINE__, #lhs_ " == " #rhs_, "" __VA_ARGS__);                         \
            test_failure_context(#lhs_ ": (%d, %d) size (%d, %d)", lhs.x, lhs.y, lhs.w, lhs.h);                        \
            test_failure_context(#rhs_ ": (%d, %d) size (%d, %d)", rhs.x, rhs.y, rhs.w, rhs.h);                        \
            bad = true;                                                                                                \
        }                                                                                                              \
        if (bad) {                                                                                                     \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

#define TEST_EXPECT_VEC2F(lhs_, rhs_, ...)                                                                             \
    do {                                                                                                               \
        pax_vec2f lhs = (pax_vec2f)(lhs_);                                                                             \
        pax_vec2f rhs = (pax_vec2f)(rhs_);                                                                             \
        if (lhs.x != rhs.x || lhs.y != rhs.y) {                                                                        \
            test_failure_message(__FILE_NAME__, __LINE__, #lhs_ " == " #rhs_, "" __VA_ARGS__);                         \
            test_failure_context(#lhs_ ": (%f, %f)", lhs.x, lhs.y);                                                    \
            test_failure_context(#rhs_ ": (%f, %f)", rhs.x, rhs.y);                                                    \
        }                                                                                                              \
    } while (0)

#define TEST_EXPECT_RECTF(lhs_, rhs_, ...)                                                                             \
    do {                                                                                                               \
        pax_rectf lhs   = (pax_rectf)(lhs_);                                                                           \
        bool      z_lhs = (lhs.w == 0 || lhs.h == 0);                                                                  \
        pax_rectf rhs   = (pax_rectf)(rhs_);                                                                           \
        bool      z_rhs = (rhs.w == 0 || rhs.h == 0);                                                                  \
        bool      bad   = false;                                                                                       \
        if (z_lhs) {                                                                                                   \
            TEST_EXPECT_FLOAT(lhs.w, 0, "h=0 must imply w=0");                                                         \
            TEST_EXPECT_FLOAT(lhs.h, 0, "w=0 must imply h=0");                                                         \
            bad = true;                                                                                                \
        }                                                                                                              \
        if (z_rhs) {                                                                                                   \
            TEST_EXPECT_FLOAT(rhs.w, 0, "h=0 must imply w=0");                                                         \
            TEST_EXPECT_FLOAT(rhs.h, 0, "w=0 must imply h=0");                                                         \
            bad = true;                                                                                                \
        }                                                                                                              \
        if (z_lhs != z_rhs || (!z_lhs && (lhs.w != rhs.w || lhs.h != rhs.h || lhs.x != rhs.x || lhs.y != rhs.y))) {    \
            test_failure_message(__FILE_NAME__, __LINE__, #lhs_ " == " #rhs_, "" __VA_ARGS__);                         \
            test_failure_context(#lhs_ ": (%f, %f) size (%f, %f)", lhs.x, lhs.y, lhs.w, lhs.h);                        \
            test_failure_context(#rhs_ ": (%f, %f) size (%f, %f)", rhs.x, rhs.y, rhs.w, rhs.h);                        \
            bad = true;                                                                                                \
        }                                                                                                              \
        if (bad) {                                                                                                     \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)



// Check for black (transparent black for ARGB) outside the given logical
// rectangle. Report the first offending logical pixel in each affected
// direction, with north toward smaller y. Return 0 on success or 1 on overdraw.
int test_clip_spillage(pax_buf_t const *buf, pax_recti rect);

// Save the logical framebuffer or its clip/dirty diagnostic map as RGBA PAM.
bool test_save_framebuffer(pax_buf_t const *buf, char const *path);
bool test_save_clip_dirty(pax_buf_t const *buf, char const *path);

// Save both images in the working directory under a configuration-specific name.
void test_save_snapshot(pax_buf_t const *buf, char const *test_name, char const *label);

// Find the logical bounds of pixels with any masked color bits set.
pax_recti test_ink_bounds(pax_buf_t const *buf, pax_recti area, pax_col_t mask);

extern pax_font_t const *const test_fonts[];
extern size_t const test_font_count;

// The callback borrows the initialized framebuffer for the duration of the test.
// Paletted framebuffers start with transparent black at index 0 and opaque white at index 1.
int test_wrapper(int argc, char **argv, int (*test)(pax_buf_t *));
