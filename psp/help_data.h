#ifndef SHADOWSNES_HELP_DATA_H
#define SHADOWSNES_HELP_DATA_H
/*
 * Help data access. help_data.c is compiled as a standalone object.
 * String content/encoding in help_data.c must not be changed.
 */
#include "psp.h"

enum {
	HELP_EN,
	HELP_JA,
	HELP_CH,

	HELP_LANG_TOTAL
};

enum {
	HELP_SHOWPASS,
	HELP_APPLYHACKS,
	HELP_IGNORE_FIXCOL,
	HELP_IGNORE_WINCLIP,
	HELP_IGNORE_ADDSUB,
	HELP_IGNORE_PALWRITE,
	HELP_OBJ,
	HELP_BG0,
	HELP_BG1,
	HELP_BG2,
	HELP_BG3,
	HELP_EASY,
	HELP_FASTSPRITE,

	HELP_TOTAL_ENTRIES
};

extern const char *help_data_ml[HELP_LANG_TOTAL][HELP_TOTAL_ENTRIES];

#endif /* SHADOWSNES_HELP_DATA_H */
