// Unit tests for masked-left-border black level measurement (core/raw_black.h).

#include "unity.h"
#include "raw_black.h"

typedef struct {
    int base;
    int bump_x;
    int bump_y;
    int bump;
    int calls;
    int bad;
    int limit_y0, limit_y1;
    int limit_x0, limit_x1;
} test_ctx;

static unsigned short test_pixel(void *v, int x, int y)
{
    test_ctx *c = (test_ctx *)v;
    c->calls++;
    if (y < c->limit_y0 || y >= c->limit_y1 ||
        x < c->limit_x0 || x >= c->limit_x1) {
        c->bad++;
        return 9999;
    }
    if (x == c->bump_x && y == c->bump_y)
        return (unsigned short)(c->base + c->bump);
    return (unsigned short)c->base;
}

typedef struct {
    int base;
    int y0, y1;
    int x0, x1;
    int add;
} band_ctx;

static unsigned short band_pixel(void *v, int x, int y)
{
    band_ctx *b = (band_ctx *)v;
    if (y >= b->y0 && y < b->y1 && x >= b->x0 && x < b->x1)
        return (unsigned short)(b->base + b->add);
    return (unsigned short)b->base;
}

static unsigned short parity_pixel(void *v, int x, int y)
{
    (void)v;
    return (unsigned short)(2000 + ((((y & 1) << 1) | (x & 1)) * 4));
}

void setUp(void)
{
}

void tearDown(void)
{
}

void test_border_sampling_geometry_and_count(void)
{
    const int y0 = 36;
    const int rows = 4056;
    raw_black_geometry g = raw_black_geometry_init(y0, rows);
    test_ctx c = {2048, -1, -1, 0, 0, 0, y0, rows, 4, 20};

    TEST_ASSERT_EQUAL_INT(4, g.x0);
    TEST_ASSERT_EQUAL_INT(16, g.cols);
    TEST_ASSERT_EQUAL_INT(128, g.pairs);
    TEST_ASSERT_EQUAL_INT(y0, g.y0);
    TEST_ASSERT_EQUAL_INT(rows - y0 - 2, g.span);

    TEST_ASSERT_EQUAL_INT(2048, raw_black_border_mean(&g, test_pixel, &c));
    TEST_ASSERT_EQUAL_INT(2 * 16 * 128, c.calls);
    TEST_ASSERT_EQUAL_INT(0, c.bad);
}

void test_rounding_half_up_for_mean_and_channels(void)
{
    const int y0 = 36;
    const int rows = 4056;
    raw_black_geometry g = raw_black_geometry_init(y0, rows);

    // One sampled pixel raised by half of the total sample count rounds up.
    test_ctx c = {2040, 4, 36, 2048, 0, 0, y0, rows, 4, 20};
    TEST_ASSERT_EQUAL_INT(2041, raw_black_border_mean(&g, test_pixel, &c));
    TEST_ASSERT_EQUAL_INT(4096, c.calls);

    raw_black_result r = raw_black_border_measure(&g, test_pixel, &c);
    TEST_ASSERT_EQUAL_INT(2041, r.mean);
    TEST_ASSERT_EQUAL_INT(2042, r.channels[0]);
    TEST_ASSERT_EQUAL_INT(2040, r.channels[1]);
    TEST_ASSERT_EQUAL_INT(2040, r.channels[2]);
    TEST_ASSERT_EQUAL_INT(2040, r.channels[3]);

    test_ctx constant = {2048, -1, -1, 0, 0, 0, y0, rows, 4, 20};
    r = raw_black_border_measure(&g, test_pixel, &constant);
    TEST_ASSERT_EQUAL_INT(2048, r.mean);
    TEST_ASSERT_EQUAL_INT(2048, r.channels[0]);
    TEST_ASSERT_EQUAL_INT(2048, r.channels[1]);
    TEST_ASSERT_EQUAL_INT(2048, r.channels[2]);
    TEST_ASSERT_EQUAL_INT(2048, r.channels[3]);
}

void test_cfa_channel_separation_in_row_major_order(void)
{
    raw_black_geometry g = raw_black_geometry_init(36, 4056);

    raw_black_result r = raw_black_border_measure(&g, parity_pixel, 0);
    TEST_ASSERT_EQUAL_INT(2006, r.mean);
    TEST_ASSERT_EQUAL_INT(2000, r.channels[0]); // even y, even x
    TEST_ASSERT_EQUAL_INT(2004, r.channels[1]); // even y, odd x
    TEST_ASSERT_EQUAL_INT(2008, r.channels[2]); // odd y, even x
    TEST_ASSERT_EQUAL_INT(2012, r.channels[3]); // odd y, odd x
}

void test_odd_active_top_aligns_pair_to_even_row(void)
{
    band_ctx b = {1000, 36, 38, 4, 20, 2000};
    raw_black_geometry g = raw_black_geometry_init(37, 4056);

    TEST_ASSERT_EQUAL_INT(1016, raw_black_border_mean(&g, band_pixel, &b));
}

void test_last_sampled_pair_stays_inside_frame(void)
{
    const int y0 = 36;
    const int rows = 4056;
    raw_black_geometry g = raw_black_geometry_init(y0, rows);
    test_ctx c = {2000, -1, -1, 0, 0, 0, y0, rows, 4, 20};

    TEST_ASSERT_EQUAL_INT(2000, raw_black_border_mean(&g, test_pixel, &c));
    TEST_ASSERT_EQUAL_INT(0, c.bad);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_border_sampling_geometry_and_count);
    RUN_TEST(test_rounding_half_up_for_mean_and_channels);
    RUN_TEST(test_cfa_channel_separation_in_row_major_order);
    RUN_TEST(test_odd_active_top_aligns_pair_to_even_row);
    RUN_TEST(test_last_sampled_pair_stays_inside_frame);
    return UNITY_END();
}
