#ifndef PORT_MAIN_H
#define PORT_MAIN_H

extern int _GetLensCurrentFocalLength(void);
extern int _GetLensWideFocalLength(void);
extern int _GetLensTeleFocalLength(void);
extern void _get_ef_lens_name(char **name, unsigned char *length);
extern short *_get_gain_table(int index);
extern long link_bss_start;
extern long link_bss_end;
extern void boot();

#endif
