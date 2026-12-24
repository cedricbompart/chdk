#include "stubs_asm.h"

DEF_CONST(uiprop_count,                     0x000000e8) // found 0x0xe025db4a

FAKEDEF(focus_busy,                         1)
FAKEDEF(zoom_busy,                          1)
FAKEDEF(canon_shoot_menu_active,            1)

DEF(current_fb_d,                           0x0000fd84) // found 0xe00c0ae2 (0xfd58 + 0x2c)
DEF(recreview_hold,                         0x99e8) // found 0xe033c384 (0x9998 + 0x50)
DEF(simple_movie_status,                    0xb464) // found 0xe00dbb72 (0xb390 + 0x80 + 0x54)
DEF(viewport_buffers,                       0xe05e3e08)
DEF(raw_buffer_table,                       0xe05e393c) // CaptMemMan.c buffer table, literal @0xe022fcc4
DEF(degeen_gain,                            0x4e7a8) // DegeenGain.c 0xe0135f1c: digital part of the shot's sensor gain

IGNORE(bitmap_buffer)
