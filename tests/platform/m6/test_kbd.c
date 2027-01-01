// Unit tests for M6 keyboard/dial helpers (platform/m6/kbd.c).

#include "unity.h"
#include "fff.h"

#include "platform.h"
#include "lolevel.h"
#include "keyboard.h"
#include "camera_info.h"

FAKE_VALUE_FUNC(int, _PostLogicalEventToUI, int, int);
FAKE_VALUE_FUNC(int, _get_dial_hw_position, int);

#include "../../../platform/m6/kbd.c"

long dial_positions[9];
long physw_status[3];
long physw_run;
long physw_sleep_delay;

static int mock_aux_pos;
static int mock_front_pos;
static int mock_rear_pos;

static int mock_dial_position(int dial)
{
    switch (dial) {
    case 3: return mock_aux_pos;
    case 4: return mock_front_pos;
    case 5: return mock_rear_pos;
    default: return 0;
    }
}

void setUp(void)
{
    RESET_FAKE(_PostLogicalEventToUI);
    RESET_FAKE(_get_dial_hw_position);
    _get_dial_hw_position_fake.custom_fake = mock_dial_position;

    kbd_status = 0;
    jogdial_stopped = 0;
    memset(dial_positions, 0x5A, sizeof(dial_positions));
    mock_aux_pos = 0;
    mock_front_pos = 0;
    mock_rear_pos = 0;
}

void tearDown(void)
{
}

void test_releasesw_filter_passes_messages_unless_overriding(void)
{
    kbd_status = 0;
    TEST_ASSERT_EQUAL_INT(1, releasesw_filter(1));
    TEST_ASSERT_EQUAL_INT(2, releasesw_filter(2));
    TEST_ASSERT_EQUAL_INT(3, releasesw_filter(3));

    kbd_status = 1;
    TEST_ASSERT_EQUAL_INT(0, releasesw_filter(1));
    TEST_ASSERT_EQUAL_INT(0, releasesw_filter(2));
    TEST_ASSERT_EQUAL_INT(0, releasesw_filter(3));
}

void test_shutter_events_press_and_release_order(void)
{
    long released = SHOOT_BITS;
    long half_only = SHOOT_BITS & ~SHOOT_HALF_BIT;
    long full_only = SHOOT_BITS & ~SHOOT_FULL_BIT;
    long both = 0;

    send_shutter_events(released, half_only);
    TEST_ASSERT_EQUAL_UINT(1, _PostLogicalEventToUI_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0x9a1, _PostLogicalEventToUI_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_INT(0, _PostLogicalEventToUI_fake.arg1_history[0]);

    RESET_FAKE(_PostLogicalEventToUI);
    send_shutter_events(half_only, both);
    TEST_ASSERT_EQUAL_UINT(1, _PostLogicalEventToUI_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0x9a3, _PostLogicalEventToUI_fake.arg0_history[0]);

    RESET_FAKE(_PostLogicalEventToUI);
    send_shutter_events(released, both);
    TEST_ASSERT_EQUAL_UINT(2, _PostLogicalEventToUI_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0x9a1, _PostLogicalEventToUI_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_INT(0x9a3, _PostLogicalEventToUI_fake.arg0_history[1]);

    RESET_FAKE(_PostLogicalEventToUI);
    send_shutter_events(both, released);
    TEST_ASSERT_EQUAL_UINT(2, _PostLogicalEventToUI_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0x9a4, _PostLogicalEventToUI_fake.arg0_history[0]);
    TEST_ASSERT_EQUAL_INT(0x9a2, _PostLogicalEventToUI_fake.arg0_history[1]);

    RESET_FAKE(_PostLogicalEventToUI);
    send_shutter_events(full_only, released);
    TEST_ASSERT_EQUAL_UINT(1, _PostLogicalEventToUI_fake.call_count);
    TEST_ASSERT_EQUAL_INT(0x9a4, _PostLogicalEventToUI_fake.arg0_history[0]);

    RESET_FAKE(_PostLogicalEventToUI);
    send_shutter_events(released, released);
    TEST_ASSERT_EQUAL_UINT(0, _PostLogicalEventToUI_fake.call_count);
}

void test_dial_position_masks_low_two_bits(void)
{
    _get_dial_hw_position_fake.custom_fake = NULL;
    _get_dial_hw_position_fake.return_val = 0x17;
    TEST_ASSERT_EQUAL_INT(0x14, get_dial_hw_position(4));
    TEST_ASSERT_EQUAL_INT(4, _get_dial_hw_position_fake.arg0_val);

    _get_dial_hw_position_fake.return_val = 0x03;
    TEST_ASSERT_EQUAL_INT(0x00, get_dial_hw_position(5));
}

void test_handle_jogdial_blocks_and_resyncs_positions(void)
{
    mock_aux_pos = 0x0B;   // masked -> 8
    mock_front_pos = 0x15; // masked -> 20
    mock_rear_pos = 0x27;  // masked -> 36

    jogdial_stopped = 0;
    TEST_ASSERT_EQUAL_INT(1, handle_jogdial());
    TEST_ASSERT_EQUAL_INT(0x5A5A5A5A, (int)dial_positions[0]);

    jogdial_stopped = 1;
    TEST_ASSERT_EQUAL_INT(0, handle_jogdial());
    // Held event codes are cleared; previous [3..5] and current [6..8]
    // positions are both synced to the hardware positions.
    TEST_ASSERT_EQUAL_INT(0, dial_positions[0]);
    TEST_ASSERT_EQUAL_INT(0, dial_positions[1]);
    TEST_ASSERT_EQUAL_INT(0, dial_positions[2]);
    TEST_ASSERT_EQUAL_INT(8, dial_positions[3]);
    TEST_ASSERT_EQUAL_INT(20, dial_positions[4]);
    TEST_ASSERT_EQUAL_INT(36, dial_positions[5]);
    TEST_ASSERT_EQUAL_INT(8, dial_positions[6]);
    TEST_ASSERT_EQUAL_INT(20, dial_positions[7]);
    TEST_ASSERT_EQUAL_INT(36, dial_positions[8]);
}

void test_jogdial_direction_tracks_rear_then_front(void)
{
    // One sequence because the direction helper keeps previous positions internally.
    mock_rear_pos = 4;
    mock_front_pos = 0;
    TEST_ASSERT_EQUAL_INT(JOGDIAL_RIGHT, get_jogdial_direction());

    mock_front_pos = 8;
    TEST_ASSERT_EQUAL_INT(FRONTDIAL_RIGHT, get_jogdial_direction());

    mock_rear_pos = 0;
    TEST_ASSERT_EQUAL_INT(JOGDIAL_LEFT, get_jogdial_direction());

    mock_front_pos = 0;
    TEST_ASSERT_EQUAL_INT(FRONTDIAL_LEFT, get_jogdial_direction());

    TEST_ASSERT_EQUAL_INT(0, get_jogdial_direction());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_releasesw_filter_passes_messages_unless_overriding);
    RUN_TEST(test_shutter_events_press_and_release_order);
    RUN_TEST(test_dial_position_masks_low_two_bits);
    RUN_TEST(test_handle_jogdial_blocks_and_resyncs_positions);
    RUN_TEST(test_jogdial_direction_tracks_rear_then_front);
    return UNITY_END();
}
