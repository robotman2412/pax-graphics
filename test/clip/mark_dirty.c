
#include "pax_gfx.h"
#include "pax_types.h"
#include "testcase.h"

static int mark_dirty_test(pax_buf_t *gfx) {
    if (pax_buf_get_orientation(gfx) != PAX_O_UPRIGHT) {
        printf("Only applicable for upright buffers, skipped...\n");
        TEST_SKIPPED();
    }

    pax_vec2i const dim = pax_buf_get_dims(gfx);

    pax_recti const clip = {2, 2, 2, 3};
    pax_recti       dirty;
    pax_set_clip(gfx, clip);
    TEST_EXPECT_RECTI(pax_get_clip(gfx), clip);

    pax_mark_dirty0_clipped(gfx);
    TEST_ASSERT(pax_is_dirty(gfx));
    dirty = pax_get_dirty(gfx);
    TEST_EXPECT_RECTI(dirty, clip);

    pax_mark_clean(gfx);
    TEST_ASSERT(!pax_is_dirty(gfx));

    struct ooc_dirty1 {
        pax_vec2i point;
        pax_vec2i clamped;
    };

    // clang-format off
    struct ooc_dirty1 const ooc[] = {
        {{    1,     2}, {2, 2}},
        {{   -1,    -1}, {2, 2}},
        {{    4,     2}, {3, 2}},
        {{    4,     3}, {3, 3}},
        {{    4,     4}, {3, 4}},
        {{    2,     5}, {2, 4}},
        {{    3,     5}, {3, 4}},
        {{dim.x, dim.y}, {3, 4}},
        {{dim.x,     0}, {3, 2}},
        {{    0, dim.y}, {2, 4}},
    };
    // clang-format on
    size_t const ooc_len = sizeof(ooc) / sizeof(struct ooc_dirty1);

    // Clipped OOB should remain clean.
    for (size_t i = 0; i < ooc_len; i++) {
        pax_mark_dirty1_clipped(gfx, ooc[i].point.x, ooc[i].point.y);
        TEST_ASSERT(!pax_is_dirty(gfx), "point: (%d, %d)", ooc[i].point.x, ooc[i].point.y);
        dirty = pax_get_dirty(gfx);
        TEST_EXPECT_INT(dirty.w, 0, "point: (%d, %d)", ooc[i].point.x, ooc[i].point.y);
        TEST_EXPECT_INT(dirty.h, 0, "point: (%d, %d)", ooc[i].point.x, ooc[i].point.y);
    }

    // Clamped OOB has exact expected dirty points.
    for (size_t i = 0; i < ooc_len; i++) {
        pax_mark_dirty1_clamped(gfx, ooc[i].point.x, ooc[i].point.y);
        pax_recti expect = {ooc[i].clamped.x, ooc[i].clamped.y, 1, 1};
        TEST_ASSERT(pax_is_dirty(gfx));
        dirty = pax_get_dirty(gfx);
        TEST_EXPECT_RECTI(dirty, expect);
        pax_mark_clean(gfx);
    }

    struct {
        pax_recti input;
        pax_recti expected;
    } const rectangles[] = {
        {{2, 3, 1, 1}, {2, 3, 1, 1}},
        {{2, 2, 2, 3}, {2, 2, 2, 3}},
        {{-1, -1, 6, 7}, {2, 2, 2, 3}},
        {{1, 3, 2, 1}, {2, 3, 1, 1}},
        {{3, 3, 2, 1}, {3, 3, 1, 1}},
        {{2, 1, 2, 2}, {2, 2, 2, 1}},
        {{2, 4, 2, 2}, {2, 4, 2, 1}},
        {{0, 2, 2, 3}, {0, 0, 0, 0}},
        {{4, 2, 2, 3}, {0, 0, 0, 0}},
        {{2, 0, 2, 2}, {0, 0, 0, 0}},
        {{2, 5, 2, 2}, {0, 0, 0, 0}},
        {{2, 2, 0, 3}, {0, 0, 0, 0}},
        {{2, 2, 2, 0}, {0, 0, 0, 0}},
    };

    for (size_t i = 0; i < sizeof(rectangles) / sizeof(rectangles[0]); i++) {
        pax_recti const input    = rectangles[i].input;
        pax_recti const expected = rectangles[i].expected;
        pax_mark_dirty2_clipped(gfx, input.x, input.y, input.w, input.h);
        TEST_ASSERT(pax_is_dirty(gfx) == (expected.w > 0), "rectangle case %zu", i);
        dirty = pax_get_dirty(gfx);
        if (expected.w > 0) {
            TEST_EXPECT_RECTI(dirty, expected);
        } else {
            TEST_EXPECT_INT(dirty.w, 0, "rectangle case %zu", i);
            TEST_EXPECT_INT(dirty.h, 0, "rectangle case %zu", i);
        }
        pax_mark_clean(gfx);
    }

    pax_recti const first = {2, 2, 1, 1};
    pax_mark_dirty2_clipped(gfx, 1, 1, 2, 2);
    pax_mark_dirty2_clipped(gfx, 4, 2, 2, 3);
    TEST_EXPECT_RECTI(pax_get_dirty(gfx), first);
    pax_mark_dirty2_clipped(gfx, 3, 4, 2, 2);
    TEST_EXPECT_RECTI(pax_get_dirty(gfx), clip);

    pax_mark_clean(gfx);
    pax_set_clip(gfx, ((pax_recti){2, 2, 0, 3}));
    pax_mark_dirty2_clipped(gfx, clip.x, clip.y, clip.w, clip.h);
    TEST_ASSERT(!pax_is_dirty(gfx));

    TEST_OK();
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, mark_dirty_test);
}
