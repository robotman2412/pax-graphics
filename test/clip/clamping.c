
#include "pax_gfx.h"
#include "testcase.h"

static int clamping_test(pax_buf_t *gfx) {
    pax_vec2i dim = pax_buf_get_dims(gfx);

    pax_recti clip;

    printf("Clip below buffer\n");
    pax_clip(gfx, 0, dim.y, dim.x, 10);
    clip = pax_get_clip(gfx);
    TEST_EXPECT_INT(clip.w, 0);
    TEST_EXPECT_INT(clip.h, 0);

    printf("Clip above buffer\n");
    pax_clip(gfx, 0, -10, dim.x, 10);
    clip = pax_get_clip(gfx);
    TEST_EXPECT_INT(clip.w, 0);
    TEST_EXPECT_INT(clip.h, 0);

    printf("Clip to left of buffer\n");
    pax_clip(gfx, -10, 0, 10, dim.y);
    clip = pax_get_clip(gfx);
    TEST_EXPECT_INT(clip.w, 0);
    TEST_EXPECT_INT(clip.h, 0);

    printf("Clip to right of buffer\n");
    pax_clip(gfx, dim.x, 0, 10, dim.y);
    clip = pax_get_clip(gfx);
    TEST_EXPECT_INT(clip.w, 0);
    TEST_EXPECT_INT(clip.h, 0);

    TEST_OK();
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, clamping_test);
}
