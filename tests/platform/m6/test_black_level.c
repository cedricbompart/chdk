// Unit tests for M6 Canon black-level word mapping (platform/m6/black_level.c).
// The word order and values were checked against CR2 ColorData in the camera register test.

#include "unity.h"

#include "../../../platform/m6/black_level.c"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_canon_black_level_word_order_and_channels(void)
{
    // OrbbenMan words: 0 = G1, 1 = R, 2 = B, 3 = G2; only the low 16 bits count.
    const unsigned int words[4] = {
        0x123407f8, // G1 = 2040
        0xabcd07ec, // R  = 2028
        0x555507ee, // B  = 2030
        0x999907f8, // G2 = 2040
    };
    int levels[4] = { -1, -1, -1, -1 };
    int mean = -1;

    canon_black_levels(words, levels, &mean);

    TEST_ASSERT_EQUAL_INT(2028, levels[0]); // R
    TEST_ASSERT_EQUAL_INT(2040, levels[1]); // G1
    TEST_ASSERT_EQUAL_INT(2040, levels[2]); // G2
    TEST_ASSERT_EQUAL_INT(2030, levels[3]); // B
    TEST_ASSERT_EQUAL_INT(2035, mean);      // 2034.5 rounds half up
}

void test_canon_black_level_rounding_and_rejection(void)
{
    const unsigned int half_up[4] = { 2000, 2000, 2002, 2000 };
    const unsigned int zero_r[4] = { 2040, 0, 2030, 2040 };
    const unsigned int at_low[4] = { 255, 255, 255, 255 };
    const unsigned int at_high[4] = { 4095, 4095, 4095, 4095 };
    const unsigned int too_low[4] = { 2040, 254, 2030, 2040 };
    const unsigned int too_high[4] = { 2040, 2040, 2030, 4096 };
    int levels[4];
    int mean;

    canon_black_levels(half_up, levels, &mean);
    TEST_ASSERT_EQUAL_INT(2000, levels[0]);
    TEST_ASSERT_EQUAL_INT(2000, levels[1]);
    TEST_ASSERT_EQUAL_INT(2000, levels[2]);
    TEST_ASSERT_EQUAL_INT(2002, levels[3]);
    TEST_ASSERT_EQUAL_INT(2001, mean); // 2000.5 rounds half up

    levels[0] = levels[1] = levels[2] = levels[3] = -1;
    mean = -1;
    canon_black_levels(zero_r, levels, &mean);
    TEST_ASSERT_EQUAL_INT(0, mean);
    TEST_ASSERT_EQUAL_INT(0, levels[0]);
    TEST_ASSERT_EQUAL_INT(0, levels[1]);
    TEST_ASSERT_EQUAL_INT(0, levels[2]);
    TEST_ASSERT_EQUAL_INT(0, levels[3]);

    canon_black_levels(at_low, levels, &mean);
    TEST_ASSERT_EQUAL_INT(255, levels[0]);
    TEST_ASSERT_EQUAL_INT(255, levels[1]);
    TEST_ASSERT_EQUAL_INT(255, levels[2]);
    TEST_ASSERT_EQUAL_INT(255, levels[3]);
    TEST_ASSERT_EQUAL_INT(255, mean);

    canon_black_levels(at_high, levels, &mean);
    TEST_ASSERT_EQUAL_INT(4095, levels[0]);
    TEST_ASSERT_EQUAL_INT(4095, levels[1]);
    TEST_ASSERT_EQUAL_INT(4095, levels[2]);
    TEST_ASSERT_EQUAL_INT(4095, levels[3]);
    TEST_ASSERT_EQUAL_INT(4095, mean);

    levels[0] = levels[1] = levels[2] = levels[3] = -1;
    mean = -1;
    canon_black_levels(too_low, levels, &mean);
    TEST_ASSERT_EQUAL_INT(0, mean);
    TEST_ASSERT_EQUAL_INT(0, levels[0]);
    TEST_ASSERT_EQUAL_INT(0, levels[1]);
    TEST_ASSERT_EQUAL_INT(0, levels[2]);
    TEST_ASSERT_EQUAL_INT(0, levels[3]);

    levels[0] = levels[1] = levels[2] = levels[3] = -1;
    mean = -1;
    canon_black_levels(too_high, levels, &mean);
    TEST_ASSERT_EQUAL_INT(0, mean);
    TEST_ASSERT_EQUAL_INT(0, levels[0]);
    TEST_ASSERT_EQUAL_INT(0, levels[1]);
    TEST_ASSERT_EQUAL_INT(0, levels[2]);
    TEST_ASSERT_EQUAL_INT(0, levels[3]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_canon_black_level_word_order_and_channels);
    RUN_TEST(test_canon_black_level_rounding_and_rejection);
    return UNITY_END();
}
