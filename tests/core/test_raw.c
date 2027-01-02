// Unit tests for the RAW EV histogram (modules/raw_ev_histo.c).
//
// Covers commit 5ff22ab:
//   - black level 511 must not overflow the 1/9-stop histogram bucket arrays
//     and dark pixels must stay in the darkest bucket of their own channel
//   - the raw-to-bucket table must be rebuilt when the per-shot white level changes
//   - R, averaged G1/G2 and B samples must be binned into separate channels

#include "unity.h"
#include "fff.h"

#include "camera_info.h"
#include "conf.h"
#include "raw.h"
#include "file_counter.h"

#define RAW_DIM 16
static unsigned short mock_raw[RAW_DIM][RAW_DIM];

FAKE_VALUE_FUNC(unsigned short, get_raw_pixel, unsigned int, unsigned int);

// Include the module under test so the test can inspect its histogram state directly.
#include "../../modules/raw_ev_histo.c"

static unsigned short mock_get_raw_pixel(unsigned int x, unsigned int y)
{
    return mock_raw[y & (RAW_DIM - 1)][x & (RAW_DIM - 1)];
}

static void fill_raw_uniform(unsigned short value)
{
    int x, y;
    for (y = 0; y < RAW_DIM; y++)
        for (x = 0; x < RAW_DIM; x++)
            mock_raw[y][x] = value;
}

static void fill_raw_bayer(unsigned short r, unsigned short g1,
                           unsigned short g2, unsigned short b)
{
    int x, y;
    for (y = 0; y < RAW_DIM; y++)
    {
        for (x = 0; x < RAW_DIM; x++)
        {
            if ((y & 1) == 0)
                mock_raw[y][x] = (x & 1) == 0 ? r : g1;
            else
                mock_raw[y][x] = (x & 1) == 0 ? g2 : b;
        }
    }
}

static unsigned int histo_total(int channel)
{
    int i;
    unsigned int sum = 0;
    for (i = 0; i < EV_MAX14; i++)
        sum += rh.histo[channel][i];
    return sum;
}

static int histo_single_bucket(int channel, unsigned int count)
{
    int i;
    int found = -1;
    for (i = 0; i < EV_MAX14; i++)
    {
        if (rh.histo[channel][i] == count)
        {
            if (found != -1)
                return -1;
            found = i;
        }
    }
    return found;
}

static void assert_only_bucket(int channel, int bucket, unsigned int count)
{
    int i;
    for (i = 0; i < EV_MAX14; i++)
    {
        if (i == bucket)
            TEST_ASSERT_EQUAL_UINT_MESSAGE(count, rh.histo[channel][i], "expected bucket");
        else
            TEST_ASSERT_EQUAL_UINT_MESSAGE(0, rh.histo[channel][i], "unexpected bucket");
    }
}

void setUp(void)
{
    int i;

    if (r2h)
    {
        free(r2h);
        r2h = 0;
    }
    running = 0;
    histo_ready = 0;
    histo_drawn = 0;
    histo_drawn_cnt = 0;
    last_black_level = -1;
    last_white_level = 0;
    last_playback_img[0] = 0;
    last_playback_file[0] = 0;
    memset(&rh, 0, sizeof(rh));
    memset(&camera_sensor, 0, sizeof(camera_sensor));
    memset(&conf, 0, sizeof(conf));
    memset(mock_raw, 0, sizeof(mock_raw));

    RESET_FAKE(get_raw_pixel);
    get_raw_pixel_fake.custom_fake = mock_get_raw_pixel;

    camera_sensor.bits_per_pixel = 14;
    camera_sensor.black_level = 511;
    camera_sensor.white_level = 16383;
    camera_sensor.cfa_offsets[CFA_R][0] = 0;
    camera_sensor.cfa_offsets[CFA_R][1] = 0;
    camera_sensor.cfa_offsets[CFA_G1][0] = 1;
    camera_sensor.cfa_offsets[CFA_G1][1] = 0;
    camera_sensor.cfa_offsets[CFA_G2][0] = 0;
    camera_sensor.cfa_offsets[CFA_G2][1] = 1;
    camera_sensor.cfa_offsets[CFA_B][0] = 1;
    camera_sensor.cfa_offsets[CFA_B][1] = 1;
    camera_sensor.active_area.x1 = 0;
    camera_sensor.active_area.y1 = 0;
    camera_sensor.active_area.x2 = 4;
    camera_sensor.active_area.y2 = 4;

    conf.raw_ev_histo_width = 100;
    conf.raw_ev_histo_height = 100;
    conf.raw_ev_histo_xstep = 2;
    conf.raw_ev_histo_ystep = 2;
    conf.raw_ev_histo_under_threshold = 1;
    conf.raw_ev_histo_over_threshold = 1;
    conf.raw_ev_histo_ettr_pct = 1;
    conf.raw_ev_histo_save_log = 0;
    conf.raw_ev_histo_save_for_image = 0;

    running = 1;
}

void tearDown(void)
{
    running = 0;
    if (r2h)
    {
        free(r2h);
        r2h = 0;
    }
}

void test_dark_pixels_clamp_to_darkest_bucket_with_black_511(void)
{
    int ch;

    // R and B are 0; G1 and G2 are exactly at black level 511. Both are <= black.
    fill_raw_bayer(0, 511, 511, 0);

    build_raw_ev_histo();

    TEST_ASSERT_EQUAL_INT(4, rh.sample_count);
    TEST_ASSERT_LESS_OR_EQUAL_INT(EV_MAX14, rh.ev_max);
    TEST_ASSERT_GREATER_THAN_INT(0, rh.ev_max);

    for (ch = 0; ch < 3; ch++)
    {
        TEST_ASSERT_EQUAL_UINT(4, histo_total(ch));
        TEST_ASSERT_EQUAL_UINT(4, rh.under_exposed[ch]);
        TEST_ASSERT_EQUAL_UINT(0, rh.over_exposed[ch]);
        TEST_ASSERT_EQUAL_UINT(1000, rh.under_pct[ch]);
        TEST_ASSERT_EQUAL_UINT(0, rh.over_pct[ch]);
        TEST_ASSERT_EQUAL_UINT(31, rh.under_bar[ch]);
        TEST_ASSERT_EQUAL_UINT(31, rh.histo_bar[ch][rh.ev_max - 1]);
        assert_only_bucket(ch, rh.ev_max - 1, 4);
    }
}

void test_white_level_change_rebuilds_bucket_table_per_shot(void)
{
    int ch;
    int old_bucket;
    int new_bucket;

    camera_sensor.white_level = 16000;
    fill_raw_uniform(9000);

    build_raw_ev_histo();

    TEST_ASSERT_EQUAL_INT(16000, last_white_level);
    TEST_ASSERT_EQUAL_INT(4, rh.sample_count);
    old_bucket = r2h[9000];
    TEST_ASSERT_TRUE(old_bucket >= 0 && old_bucket < rh.ev_max);
    for (ch = 0; ch < 3; ch++)
    {
        TEST_ASSERT_EQUAL_UINT(0, rh.under_exposed[ch]);
        TEST_ASSERT_EQUAL_UINT(0, rh.over_exposed[ch]);
        assert_only_bucket(ch, old_bucket, 4);
    }

    // Same pixel value, lower per-shot white level; same black level and same r2h buffer.
    camera_sensor.white_level = 10000;

    build_raw_ev_histo();

    TEST_ASSERT_EQUAL_INT(10000, last_white_level);
    TEST_ASSERT_EQUAL_INT(4, rh.sample_count);
    new_bucket = r2h[9000];
    TEST_ASSERT_TRUE(new_bucket >= 0 && new_bucket < rh.ev_max);
    TEST_ASSERT_NOT_EQUAL_INT(old_bucket, new_bucket);
    for (ch = 0; ch < 3; ch++)
    {
        TEST_ASSERT_EQUAL_UINT(0, rh.under_exposed[ch]);
        TEST_ASSERT_EQUAL_UINT(0, rh.over_exposed[ch]);
        assert_only_bucket(ch, new_bucket, 4);
    }

    // Raw values above the new white level are mapped to the top bucket, not left stale.
    TEST_ASSERT_EQUAL_UINT(0, r2h[10001]);
    TEST_ASSERT_EQUAL_UINT(0, r2h[12000]);
    TEST_ASSERT_EQUAL_UINT(0, r2h[(1 << 14) - 1]);

    fill_raw_uniform(12000);
    build_raw_ev_histo();

    TEST_ASSERT_EQUAL_INT(10000, last_white_level);
    for (ch = 0; ch < 3; ch++)
    {
        TEST_ASSERT_EQUAL_UINT(0, rh.under_exposed[ch]);
        TEST_ASSERT_EQUAL_UINT(4, rh.over_exposed[ch]);
        TEST_ASSERT_EQUAL_UINT(0, rh.under_pct[ch]);
        TEST_ASSERT_EQUAL_UINT(1000, rh.over_pct[ch]);
        TEST_ASSERT_EQUAL_UINT(31, rh.over_bar[ch]);
        TEST_ASSERT_EQUAL_UINT(31, rh.histo_bar[ch][0]);
        TEST_ASSERT_EQUAL_INT(-1, rh.ettr_hint[ch]);
        assert_only_bucket(ch, 0, 4);
    }
}

void test_build_ignored_when_not_running(void)
{
    running = 0;
    rh.sample_count = 7;
    rh.histo[0][0] = 3;
    fill_raw_uniform(5000);

    build_raw_ev_histo();

    TEST_ASSERT_EQUAL_UINT(7, rh.sample_count);
    TEST_ASSERT_EQUAL_UINT(3, rh.histo[0][0]);
    TEST_ASSERT_EQUAL_UINT(0, get_raw_pixel_fake.call_count);
}

void test_bayer_cfa_channels_are_separated(void)
{
    int r_bucket, g_bucket, b_bucket;

    fill_raw_bayer(1000, 2000, 4000, 6000);

    build_raw_ev_histo();

    TEST_ASSERT_EQUAL_INT(4, rh.sample_count);
    TEST_ASSERT_EQUAL_UINT(16, get_raw_pixel_fake.call_count);

    r_bucket = r2h[1000];
    g_bucket = r2h[(2000 + 4000) / 2];
    b_bucket = r2h[6000];

    TEST_ASSERT_TRUE(r_bucket >= 0 && r_bucket < rh.ev_max);
    TEST_ASSERT_TRUE(g_bucket >= 0 && g_bucket < rh.ev_max);
    TEST_ASSERT_TRUE(b_bucket >= 0 && b_bucket < rh.ev_max);
    TEST_ASSERT_TRUE(r_bucket != g_bucket);
    TEST_ASSERT_TRUE(g_bucket != b_bucket);
    TEST_ASSERT_TRUE(r_bucket != b_bucket);
    // Darker raw values map to darker (higher-numbered) buckets.
    TEST_ASSERT_GREATER_THAN_INT(g_bucket, r_bucket);
    TEST_ASSERT_GREATER_THAN_INT(b_bucket, g_bucket);

    TEST_ASSERT_EQUAL_UINT(0, rh.under_exposed[0]);
    TEST_ASSERT_EQUAL_UINT(0, rh.over_exposed[0]);
    TEST_ASSERT_EQUAL_UINT(4, histo_total(0));
    assert_only_bucket(0, r_bucket, 4);

    TEST_ASSERT_EQUAL_UINT(0, rh.under_exposed[1]);
    TEST_ASSERT_EQUAL_UINT(0, rh.over_exposed[1]);
    TEST_ASSERT_EQUAL_UINT(4, histo_total(1));
    assert_only_bucket(1, g_bucket, 4);

    TEST_ASSERT_EQUAL_UINT(0, rh.under_exposed[2]);
    TEST_ASSERT_EQUAL_UINT(0, rh.over_exposed[2]);
    TEST_ASSERT_EQUAL_UINT(4, histo_total(2));
    assert_only_bucket(2, b_bucket, 4);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dark_pixels_clamp_to_darkest_bucket_with_black_511);
    RUN_TEST(test_white_level_change_rebuilds_bucket_table_per_shot);
    RUN_TEST(test_bayer_cfa_channels_are_separated);
    RUN_TEST(test_build_ignored_when_not_running);
    return UNITY_END();
}
