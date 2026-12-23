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

// fixed in BmpDDev.c: buffers 0x7fe80000/0x7fd00000 (@0xe0110abe), opacity 0x7fc40000 if the buffer is 0x7fe80000,
// else 0x7fb80000 (@0xe0110996). The firmware's runtime pointer pair (finsig bitmap_buffer 0xc6fc) is IGNOREd in stubs_min.S
char *bitmap_buffer[2] = { (char*) 0x7FE80000, (char*) 0x7FD00000 };
void *opacity_buffer[2] = { (void*) 0x7FC40000, (void*) 0x7FB80000 };

int display_needs_refresh = 0;

unsigned char* chdk_rgba = NULL;

int bm_h = CB_H;

#endif
