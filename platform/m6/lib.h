#ifndef PORT_LIB_H
#define PORT_LIB_H

#define LED   0xD20801E0 // green LED on the back
#define CB_W  480
#define CB_H  270

extern int active_bitmap_buffer;
extern void *viewport_buffers[];
extern void *_GetActiveViewportBuffer();
extern char *current_raw_addr;
extern void *current_fb_d;
extern char jpeg_count_str[];

extern void _transfer_src_overlay(int);
extern int displaytype;
extern int _GetVRAMHPixelsSize();
extern int _GetVRAMVPixelsSize();

#endif
