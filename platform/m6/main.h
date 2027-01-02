#ifndef PORT_MAIN_H
#define PORT_MAIN_H

// Canon's digital part of the sensor gain (DegeenGain.c 0xe0135f1c).
typedef struct {
	short gain;         // sensor gain asked for
	short extra;        // digital gain above the top sensor step (ISO 12800 and up)
	short trim;         // digital trim to the chosen step, -1/2 to +1/2 stop
	short pad;
	int   table;        // gain table asked for
	int   table_used;   // gain table the trim comes from
	int   mode;         // 1 and 2 leave extra and trim unchanged
} degeen_gain_t;

extern int _GetLensCurrentFocalLength(void);
extern int _GetLensWideFocalLength(void);
extern int _GetLensTeleFocalLength(void);
extern void _get_ef_lens_name(char **name, unsigned char *length);
extern short *_get_gain_table(int index);
extern degeen_gain_t degeen_gain;
extern long link_bss_start;
extern long link_bss_end;
extern void boot();

#endif
