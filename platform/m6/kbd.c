#include "lolevel.h"
#include "platform.h"
#include "core.h"
#include "keyboard.h"
#include "kbd_common.h"

#include "kbd.h"

/*
 * Shutter (GM1.01A firmware, PhySwIsr.c)
 *
 * The shutter is not in the physw key table. The PhySw_ReleaseSw task
 * (0xe0070b27) handles it:
 * - switch 0 = SW1 (half), GPIO 0xd5013054; switch 1 = SW2 (full), GPIO 0xd5013050
 *   (table at 0xe05e4f34). Bit 0 of the GPIO is 0 while the switch is pressed.
 * - messages 1/2 come from the GPIO interrupts on a press; message 3 polls the
 *   GPIOs every 10 ms to find releases. A switch state machine (sub_e0070a44)
 *   sends the shutter events.
 *
 * CHDK reads the shutter from the GPIOs into its own bits of word 1, which the
 * firmware key table does not use (SHOOT_HALF_BIT, SHOOT_FULL_BIT).
 *
 * While CHDK overrides the keys, releasesw_filter swallows the release task
 * messages, so the firmware state machine stays idle and real presses do not
 * reach the UI. CHDK presses the shutter with the UI logical events instead
 * (PressSwOne/UnpressSwOne, PressSwTwo/UnpressSwTwo, levent table 0xe06b81a4).
 * Driving the state machine itself was tried: a half press works, but the UI
 * does not shoot on its full press event. When the override ends, CHDK sends
 * the releases for what it pressed and restarts the polling (message 3).
 */

#define SW1_GPIO        ((volatile long *)0xd5013054)
#define SW2_GPIO        ((volatile long *)0xd5013050)
#define SW_PRESSED(g)   ((*(g) & 1) == 0)

#define SHOOT_HALF_BIT  0x00020000  // CHDK bits in word 1 (0 = pressed)
#define SHOOT_FULL_BIT  0x00040000
#define SHOOT_BITS      (SHOOT_HALF_BIT | SHOOT_FULL_BIT)

static volatile long kbd_status = 0;

// use by kbd_common
long kbd_new_state[3] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
long kbd_prev_state[3] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
long kbd_mod_state[3] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };

// "Found @" lines from finsig: the firmware key table entry; "levent" there is the event code in that
// table, not an ID in the logical event table (levent_table 0xe06b81a4, e.g. PressRightButton 0x81c)
KeyMap keymap[] = {
		{ 0, KEY_PLAYBACK,        0x00000002 }, // Found @0xe05e4cdc, levent 0x101 (uses inverted logic in physw_status)
		{ 0, KEY_WIFI,            0x00000004 }, // Found @0xe05e4ce4, levent 0x103 (uses inverted logic in physw_status)
		{ 1, KEY_MENU,            0x00000080 }, // Found @0xe05e4d1c, levent 0x15
		{ 1, KEY_UP,              0x00000100 }, // Found @0xe05e4d24, levent 0x06
		{ 1, KEY_DOWN,            0x00000200 }, // Found @0xe05e4d2c, levent 0x07
		{ 1, KEY_RIGHT,           0x00000400 }, // Found @0xe05e4d34, levent 0x09
		{ 1, KEY_LEFT,            0x00000800 }, // Found @0xe05e4d3c, levent 0x08
		{ 1, KEY_SET,             0x00001000 }, // Found @0xe05e4d44, levent 0x0a
		// no KEY_ERASE: the camera has no Erase button (Erase is the Down key)
		{ 1, KEY_FACE,            0x00002000 }, // Found @0xe05e4d4c, levent 0x0c (AF frame selector)
		{ 1, KEY_AE_LOCK,         0x00004000 }, // Found @0xe05e4d54, levent 0x12 (AE lock)
		{ 1, KEY_DISPLAY,         0x00008000 }, // Found @0xe05e4d5c, levent 0x0b (Disp/Info)
		{ 1, KEY_PRINT,           0x00010000 }, // Found @0xe05e4d64, levent 0x10 (Shortcut/M-Fn)
		{ 1, KEY_SHOOT_FULL,      SHOOT_BITS },     // from the shutter GPIOs, see above
		{ 1, KEY_SHOOT_FULL_ONLY, SHOOT_FULL_BIT },
		{ 1, KEY_SHOOT_HALF,      SHOOT_HALF_BIT },
		{ 2, KEY_VIDEO,           0x00002000 }, // Found @0xe05e4db4, levent 0x02
		{ 0, 0, 0 } };

/*
 * Called by task_PhySw_ReleaseSw_my (boot.c) for each message of the release
 * task. Returns the message to handle, 0 to swallow it while CHDK overrides.
 */
int releasesw_filter(int msg) {
	return kbd_status ? 0 : msg;
}

// shutter switches with their UI events (levent table 0xe06b81a4), half first
static const struct {
	long bit;
	short press, unpress;
} shutter_sw[2] = {
	{ SHOOT_HALF_BIT, 0x9a1, 0x9a2 }, // PressSwOne, UnpressSwOne
	{ SHOOT_FULL_BIT, 0x9a3, 0x9a4 }, // PressSwTwo, UnpressSwTwo
};

/*
 * Send the UI events for a change of the CHDK shutter state (0 = pressed), in
 * the order of a real press: half before full, full released before half.
 */
static void send_shutter_events(long prev, long cur) {
	int i;
	for (i = 0; i < 2; i++) {
		if ((prev & ~cur) & shutter_sw[i].bit) {
			_PostLogicalEventToUI(shutter_sw[i].press, 0);
		}
	}
	for (i = 1; i >= 0; i--) {
		if ((cur & ~prev) & shutter_sw[i].bit) {
			_PostLogicalEventToUI(shutter_sw[i].unpress, 0);
		}
	}
}

/**
 * @header usb_remote.h
 */
int get_usb_bit() {
	long usb_physw[3];
	usb_physw[USB_IDX] = 0;
	_kbd_read_keys_r2(usb_physw);
	return ((usb_physw[USB_IDX] & USB_MASK) == USB_MASK);
}

/**
 * @header kbd_common.h
 */
void kbd_fetch_data(long *dst) {
	_GetKbdState(dst);
	_kbd_read_keys_r2(dst);
}

/*
 * Dials (GM1.01A firmware, RotaryEncoder_Camif.c)
 *
 * Three rotary encoders in the firmware table 0xe06b3450:
 *   hw 3 (0xe06b3450), hw 4 (0xe06b3488), hw 5 (0xe06b34c0).
 * hw 4 (SubEDial, the front dial) and hw 5 (EDial, the rear dial around the
 * shutter button) have UI events 0x20000b08..0x20000b0b (event map records
 * 0xe1161244..0xe11612ac); hw 3 has events 0x20000b02/b03 without UI events.
 *
 * Three 3-long arrays follow each other from 0x000f40e0:
 *   [0..2] 0x000f40e0: held event codes, cleared by dispatch
 *   [3..5] 0x000f40ec: positions when the last event was emitted
 *   [6..8] 0x000f40f8: current positions (stepped by sub_e0200f52)
 * The poll loop sub_e0200fe6 stores the hardware positions in [6..8] and
 * sub_e0200f52 compares them with [3..5], updating [6..8]; sub_e0201094
 * posts the UI event, stores its code in [0..2] and copies [6..8] to [3..5].
 * The dispatch loop sub_e020113e turns dial movement into UI events.  While
 * CHDK stops the dials, sub_e00701f2_my (boot.c) skips that dispatch and
 * handle_jogdial clears the held event codes and keeps both position arrays
 * in sync, so no stale movement is emitted when the dials are released.
 */
#define DIAL_HW_AUX    3
#define DIAL_HW_FRONT  4
#define DIAL_HW_REAR   5

int jogdial_stopped = 0;
extern long dial_positions[9];

int get_dial_hw_position(int dial) {
	extern int _get_dial_hw_position(int dial);
	return _get_dial_hw_position(dial) & ~3;
}

long get_jogdial_direction(void) {
	static int new_jogdial = 0, old_jogdial = 0, new_frontdial = 0, old_frontdial = 0;

	old_jogdial = new_jogdial;
	new_jogdial = get_dial_hw_position(DIAL_HW_REAR);

	old_frontdial = new_frontdial;
	new_frontdial = get_dial_hw_position(DIAL_HW_FRONT);

	if (old_jogdial > new_jogdial) return JOGDIAL_LEFT;
	else if (old_jogdial < new_jogdial) return JOGDIAL_RIGHT;
	if (old_frontdial > new_frontdial) return FRONTDIAL_LEFT;
	else if (old_frontdial < new_frontdial) return FRONTDIAL_RIGHT;
	else return 0;
}

int handle_jogdial(void) {
	// return 0 to prevent the firmware dial handler
	if (jogdial_stopped) {
		// clear held events [0..2] and sync last-event [3..5] and current [6..8] positions
		dial_positions[0] = 0;
		dial_positions[1] = 0;
		dial_positions[2] = 0;
		// arrays follow the firmware encoder table order: hw 3, hw 4, hw 5
		dial_positions[3] = dial_positions[6] = get_dial_hw_position(DIAL_HW_AUX);
		dial_positions[4] = dial_positions[7] = get_dial_hw_position(DIAL_HW_FRONT);
		dial_positions[5] = dial_positions[8] = get_dial_hw_position(DIAL_HW_REAR);
		return 0;
	}
	return 1;
}

void jogdial_control(int c) {
	jogdial_stopped = c;
}

void my_kbd_read_keys() {
	static long kbd_status_prev = 0;
	static long shoot_prev = SHOOT_BITS;

	kbd_prev_state[0] = kbd_new_state[0];
	kbd_prev_state[1] = kbd_new_state[1];
	kbd_prev_state[2] = kbd_new_state[2];

	// note assumed kbd_pwr_on has been called if needed
	kbd_fetch_data(physw_status); // has to be physw_status

	kbd_new_state[0] = physw_status[0] ^ KEYS_INV0; // invert button(s) for CHDK use
	kbd_new_state[1] = physw_status[1] | SHOOT_BITS;
	kbd_new_state[2] = physw_status[2];

	// shutter from the release switch GPIOs
	if (SW_PRESSED(SW1_GPIO)) {
		kbd_new_state[1] &= ~SHOOT_HALF_BIT;
	}
	if (SW_PRESSED(SW2_GPIO)) {
		kbd_new_state[1] &= ~SHOOT_FULL_BIT;
	}

	iso_auto_restore();
	kbd_status = kbd_process();

	if (kbd_status) {
		// override keys; invert button(s) before writing back to physw_status
		physw_status[0] = ((kbd_new_state[0] & (~KEYS_MASK0))
				| (kbd_mod_state[0] & KEYS_MASK0)) ^ KEYS_INV0;

		physw_status[1] = (kbd_new_state[1] & (~KEYS_MASK1))
				| (kbd_mod_state[1] & KEYS_MASK1);

		physw_status[2] = (kbd_new_state[2] & (~KEYS_MASK2))
				| (kbd_mod_state[2] & KEYS_MASK2);

#ifdef CAM_HAS_JOGDIAL
		// in alt mode, block Canon from seeing dials unless an old script
		// wants them passed through
		int jogdial_shouldstop = (!camera_info.state.state_kbd_script_run
				|| camera_info.state.script_dial_control == DIAL_SCRIPT_KEYCLICK);
		if (!jogdial_stopped && jogdial_shouldstop) {
			jogdial_control(1);
			// consume any pending movement
			get_jogdial_direction();
		}
		else if (jogdial_stopped && !jogdial_shouldstop) {
			jogdial_control(0);
		}
#endif
	}
	else {
#ifdef CAM_HAS_JOGDIAL
		// not overriding: pass dial events to Canon as normal
		jogdial_control(0);
#endif
	}

	// CHDK shutter state; released for the firmware when not overriding
	long shoot = kbd_status ? (kbd_mod_state[1] & SHOOT_BITS) : SHOOT_BITS;
	if (capture_mode_busy()) {
		shoot |= shoot_prev; // hold new presses until the mode change ends, the UI drops them meanwhile
	}
	if (shoot != shoot_prev) {
		send_shutter_events(shoot_prev, shoot);
		shoot_prev = shoot;
	}
	if (!kbd_status && kbd_status_prev) {
		_post_msg_3_to_physw_releasesw(); // restart the release task polling
	}
	kbd_status_prev = kbd_status;

	// USB and SD read-only are standard
	kbd_update_physw_bits();
}

long __attribute__((naked,noinline)) wrap_kbd_p1_f() {
	asm volatile(
			"push    {r1-r7, lr}\n"
			"movs    r4, #0\n"
			"bl      my_kbd_read_keys\n"
			"b       _kbd_p1_f_cont\n"
	);

	return 0;
}

/**
 * @header lolevel.h
 */
void __attribute__((naked,noinline)) mykbd_task() {
	extern void kbd_p2_f_my();

	// initialize our own kbd_new_state[] array with the current physical status
	kbd_new_state[0] = physw_status[0] ^ KEYS_INV0;
	kbd_new_state[1] = physw_status[1] | SHOOT_BITS;
	kbd_new_state[2] = physw_status[2];

	while (physw_run) {
		_SleepTask(physw_sleep_delay);

		if (wrap_kbd_p1_f() == 1) {
			kbd_p2_f_my();
		}
	}

	_ExitTask();
}
