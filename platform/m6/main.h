#ifndef PORT_MAIN_H
#define PORT_MAIN_H

extern int _GetLensCurrentFocalLength(void);
extern int _GetLensWideFocalLength(void);
extern long link_bss_start;
extern long link_bss_end;
extern void boot();

#endif
