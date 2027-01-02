OBJS=boot.o stubs_min.o stubs_auto.o stubs_entry.o stubs_entry_2.o capt_seq.o filewrite.o
STUBS_AUTO_DEPS=boot.c capt_seq.c filewrite.c

include ../../../makefile_sub.inc

# The generated C files include these headers/C files; make must notice edits.
boot.o: ../boot_hdr.c
capt_seq.o: ../capt_seq_hdr.c ../expo_override.c
filewrite.o: ../filewrite_hdr.c
