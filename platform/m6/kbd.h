#ifndef PORT_KBD_H
#define PORT_KBD_H

extern void _GetKbdState(long*);
extern void _post_msg_3_to_physw_releasesw(void);

// called from the kbd task (my_kbd_read_keys)
extern int capture_mode_busy(void);   // shooting.c: CHDK shutter presses are held while true
extern void burst_iso_restore(void);  // sub/expo_override.c: Auto ISO back once shooting ends

#endif
