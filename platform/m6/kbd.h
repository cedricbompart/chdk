#ifndef PORT_KBD_H
#define PORT_KBD_H

extern void _GetKbdState(long*);
extern void _post_msg_3_to_physw_releasesw(void);
extern int capture_mode_busy(void);
extern void burst_iso_restore(void);

#endif
