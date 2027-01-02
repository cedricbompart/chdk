// Unit tests for shooting mode mapping in core/shooting.c.

#include "unity.h"

#include "../../core/shooting.c"

const CapturemodeMap modemap[] = {
    { MODE_M, 32770 },
    { MODE_AUTO, 32768 },
    { MODE_HYBRID_AUTO | MODE_DISABLE_RAW, 33298 },
    { MODE_P, 32773 },
    { MODE_HDR_BACKLIGHT | MODE_DISABLE_RAW, 16461 },
    { MODE_NIGHT_SCENE | MODE_DISABLE_RAW, 16954 },
    { MODE_HDR | MODE_DISABLE_RAW, 8776 },
};
const unsigned int MODESCNT = sizeof(modemap) / sizeof(modemap[0]);

void setUp(void)
{
}

void tearDown(void)
{
}

void test_chdk2canon_matches_mode_through_flags_mask(void)
{
    TEST_ASSERT_EQUAL_INT(32770, shooting_mode_chdk2canon(MODE_M));
    TEST_ASSERT_EQUAL_INT(32768, shooting_mode_chdk2canon(MODE_AUTO));
    TEST_ASSERT_EQUAL_INT(33298, shooting_mode_chdk2canon(MODE_HYBRID_AUTO));
    TEST_ASSERT_EQUAL_INT(16461, shooting_mode_chdk2canon(MODE_HDR_BACKLIGHT));
    TEST_ASSERT_EQUAL_INT(16954, shooting_mode_chdk2canon(MODE_NIGHT_SCENE));
    TEST_ASSERT_EQUAL_INT(8776, shooting_mode_chdk2canon(MODE_HDR));
    TEST_ASSERT_EQUAL_INT(32773, shooting_mode_chdk2canon(MODE_P));
    TEST_ASSERT_EQUAL_INT(-1, shooting_mode_chdk2canon(MODE_AV));
}

void test_canon2chdk_returns_full_hackmode_with_flags(void)
{
    TEST_ASSERT_EQUAL_INT(MODE_HYBRID_AUTO | MODE_DISABLE_RAW,
                          shooting_mode_canon2chdk(33298));
    TEST_ASSERT_EQUAL_INT(MODE_HDR_BACKLIGHT | MODE_DISABLE_RAW,
                          shooting_mode_canon2chdk(16461));
    TEST_ASSERT_EQUAL_INT(MODE_NIGHT_SCENE | MODE_DISABLE_RAW,
                          shooting_mode_canon2chdk(16954));
    TEST_ASSERT_EQUAL_INT(MODE_HDR | MODE_DISABLE_RAW,
                          shooting_mode_canon2chdk(8776));
    TEST_ASSERT_EQUAL_INT(0, shooting_mode_canon2chdk(9999));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_chdk2canon_matches_mode_through_flags_mask);
    RUN_TEST(test_canon2chdk_returns_full_hackmode_with_flags);
    return UNITY_END();
}
