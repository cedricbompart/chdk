// Unit tests for M6 1.01A FsIoNotify filename filtering (check_fsio_skip).

#include "unity.h"

#include "../../../../../platform/m6/sub/boot_hdr.c"

static unsigned char msg[0x80] __attribute__((aligned(4)));
static char short_name[64];
static char long_name[64];

extern int mock_free_calls;
extern void *mock_last_freed;

static void set_msg(const char *name, const char *longptr)
{
    memset(msg, 0, sizeof(msg));
    memset(short_name, 0, sizeof(short_name));
    memset(long_name, 0, sizeof(long_name));
    strcpy(short_name, name);
    if (longptr)
        strcpy(long_name, longptr);
    char *p = longptr ? long_name : 0;
    memcpy(msg + 0x6c, &p, sizeof(p));
    strcpy((char *)msg + 4, short_name);
}

void setUp(void)
{
    memset(msg, 0, sizeof(msg));
    memset(short_name, 0, sizeof(short_name));
    memset(long_name, 0, sizeof(long_name));
    mock_free_calls = 0;
    mock_last_freed = 0;
}

void tearDown(void)
{
}

void test_fsio_skip_ignores_jpg_and_cr2(void)
{
    set_msg("A/DCIM/100CANON/IMG_0001.JPG", 0);
    TEST_ASSERT_EQUAL_INT(0, check_fsio_skip((char *)msg));

    set_msg("A/DCIM/100CANON/IMG_0001.CR2", 0);
    TEST_ASSERT_EQUAL_INT(0, check_fsio_skip((char *)msg));

    set_msg("A/DCIM/100CANON/IMG_0001.JPG", "A/DCIM/100CANON/IMG_0001.JPG");
    TEST_ASSERT_EQUAL_INT(0, check_fsio_skip((char *)msg));
}

void test_fsio_skip_other_files_in_dcim(void)
{
    set_msg("A/DCIM/100CANON/IMG_0001.DNG", 0);
    TEST_ASSERT_EQUAL_INT(1, check_fsio_skip((char *)msg));

    set_msg("A/DCIM/100CANON/IMG_0001.THM", 0);
    TEST_ASSERT_EQUAL_INT(1, check_fsio_skip((char *)msg));

    set_msg("A/DCIM/100CANON/MVI_0001.MP4", 0);
    TEST_ASSERT_EQUAL_INT(1, check_fsio_skip((char *)msg));
}

void test_fsio_skip_requires_a_dcim_and_xxx_nnnn_pattern(void)
{
    set_msg("B/DCIM/100CANON/IMG_0001.DNG", 0);
    TEST_ASSERT_EQUAL_INT(0, check_fsio_skip((char *)msg));

    set_msg("A/DCIM/100CANON/IMG0001.DNG", 0);
    TEST_ASSERT_EQUAL_INT(0, check_fsio_skip((char *)msg));

    set_msg("A/DCIM/100CANON/IMG_0001.DNGX", 0);
    TEST_ASSERT_EQUAL_INT(0, check_fsio_skip((char *)msg));

    set_msg("A/DCIM/X.DNG", 0);
    TEST_ASSERT_EQUAL_INT(0, check_fsio_skip((char *)msg));
}

void test_fsio_skip_prefers_long_name_and_frees_it(void)
{
    char *longp;

    // Short name says JPG, but the long name is the real file name.
    longp = (char *)malloc(64);
    TEST_ASSERT_NOT_NULL(longp);
    strcpy(longp, "A/DCIM/100_1234/IMG_0001.DNG");
    memset(msg, 0, sizeof(msg));
    strcpy((char *)msg + 4, "A/DCIM/100CAN/IMG_0001.JPG");
    memcpy(msg + 0x6c, &longp, sizeof(longp));
    TEST_ASSERT_EQUAL_INT(1, check_fsio_skip((char *)msg));
    TEST_ASSERT_EQUAL_INT(1, mock_free_calls);
    TEST_ASSERT_EQUAL_PTR(longp, mock_last_freed);

    // Short name says DNG, long name says JPG: not skipped and not freed here.
    longp = (char *)malloc(64);
    TEST_ASSERT_NOT_NULL(longp);
    strcpy(longp, "A/DCIM/100CANON/IMG_0001.JPG");
    memset(msg, 0, sizeof(msg));
    strcpy((char *)msg + 4, "A/DCIM/100CAN/IMG_0001.DNG");
    memcpy(msg + 0x6c, &longp, sizeof(longp));
    TEST_ASSERT_EQUAL_INT(0, check_fsio_skip((char *)msg));
    TEST_ASSERT_EQUAL_INT(1, mock_free_calls);
    free(longp);
    TEST_ASSERT_EQUAL_INT(2, mock_free_calls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fsio_skip_ignores_jpg_and_cr2);
    RUN_TEST(test_fsio_skip_other_files_in_dcim);
    RUN_TEST(test_fsio_skip_requires_a_dcim_and_xxx_nnnn_pattern);
    RUN_TEST(test_fsio_skip_prefers_long_name_and_frees_it);
    return UNITY_END();
}
