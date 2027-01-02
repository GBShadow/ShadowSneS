#ifndef SHADOWSNES_MENU_INTERNAL_H
#define SHADOWSNES_MENU_INTERNAL_H
/*
 * Shared declarations for menu vertical slices (Phase 4).
 * Small internal header: only what menu_*.c and psp/menu.c both need.
 */
#define SNAPSHOT_MENU
#ifndef HOST_TEST_BUILD
#include "psp.h"
#include "img_jpeg.h"
#include "theme.h"
#include "snes9x.h"
#else
#include <stdint.h>
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint32_t uint32;
typedef int32_t s32;
struct SCheatData;
typedef struct IMAGE IMAGE;
#endif

#ifdef SNAPSHOT_MENU
#define SNAPSHOT_CODE()     else if (new_pad & PSP_CTRL_START) {            pg_drawframe^=1;                sprintf(str_tmp,"%s/snap%d.jpg",LaunchDir,snap++);        write_JPEG_file (str_tmp,75,(u16 *)pgGetVramAddr(0,0),480,272,512);         pg_drawframe^=1;            }
#else
#define SNAPSHOT_CODE()
#endif

#ifndef HOST_TEST_BUILD
#define PANEL_TEXTCMD_COL   COLOR_PIXEL_INK
#define PANEL_BUTTONCMD_COL COLOR_PIXEL_ACCENT
#define MENU_CHGVAL() 	os9x_beep2();menu_modified=1;

#define MENU_ONOFF(label) \
	int retval=0;\
	int to_exit=0;\
	int new_value=label;\
	if (mode) { \
		strcpy(mode, s9xTYL_msg[label ? MENU_YES : MENU_NO]); \
		return 0; \
	} \
	menu_panel_pos=479;\
	menu_cnt2=0;\
	for (;;) {		\
		menu_basic(2+to_exit);\
		if (!g_bLoop) {retval=1;break;} \
\
	mh_printLimit(menu_panel_pos + 5, 104, 479, 272, s9xTYL_msg[new_value ? MENU_YES : MENU_NO], 31 | (24 << 5)|(24 << 10)); \
	mh_printLimit(menu_panel_pos+5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE], PANEL_TEXTCMD_COL); \
    mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN,PANEL_BUTTONCMD_COL);    \
	mh_printLimit(menu_panel_pos + 5, 142, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL); \
	sprintf(str_tmp, SJIS_LEFT " %s              %s", os9x_btn_negative_str, os9x_btn_positive_str);\
    mh_printLimit(menu_panel_pos+5,142,479,272,str_tmp,PANEL_BUTTONCMD_COL);    \
        \
    if (to_exit) {\
    	if (menu_panel_pos>=479) return 0;\
    } else {\
    	if (new_pad&(os9x_btn_negative_code|PSP_CTRL_LEFT)) {\
    		os9x_beep1();\
    		to_exit=1;\
    		menu_cnt2=0;\
    	} else if (new_pad&(os9x_btn_positive_code)) {\
    		os9x_beep1();\
    		to_exit=1;\
    		menu_cnt2=0;\
    		label=new_value;\
    	} else if (new_pad&PSP_CTRL_DOWN) {    	\
	    	switch (new_value) {\
    			case 0:break;\
    			case 1:new_value=0;MENU_CHGVAL();break;    		\
    		}\
    	} else if (new_pad&PSP_CTRL_UP) {    	\
	    	switch (new_value) {\
    			case 1:break;\
    			case 0:new_value=1;MENU_CHGVAL();break;    		\
    		}\
    	}  else if (new_pad & PSP_CTRL_SELECT) {\
					if (os9x_menumusic) {\
						menu_stopmusic();\
						menu_startmusic();\
					}\
			 } SNAPSHOT_CODE() \
    }\
    /*swap screen*/ \
		pgScreenFlipV2();\
	} \
	return retval;

#define TITLE_COL           COLOR_PIXEL_ACCENT
#define PATH_COL            COLOR_PIXEL_MUTED
#define FILE_COL            COLOR_PIXEL_INK
#define DIR_COL             COLOR_PIXEL_ACCENT
#define SEL_COL             COLOR_PIXEL_FOCUS_FG
#define SELDIR_COL          COLOR_PIXEL_FOCUS_FG
#define CHEATS_ACTIVE_COL   COLOR_PIXEL_OK
#define CHEATS_DISABLED_COL COLOR_PIXEL_MUTED
#define INFOBAR_COL         COLOR_PIXEL_MUTED
#define MENU_VAL_COL        COLOR_PIXEL_ACCENT
#define CODE_COL            COLOR_PIXEL_ACCENT
#define CODE2_COL           COLOR_PIXEL_INK
#define CODE3_COL           COLOR_PIXEL_BORDER
#define GFX_COL             COLOR_PIXEL_ACCENT
#define GFX2_COL            COLOR_PIXEL_INK
#define GFX3_COL            COLOR_PIXEL_BORDER
#define GREETINGS0_COL      COLOR_PIXEL_ACCENT
#define GREETINGS_COL       COLOR_PIXEL_MUTED

#endif
typedef struct {
		char label[64];
		s32	help_index;
		int (*menu_func)(char *mode);
		int	*value_int;
		int	values_list_size;
		int values_list[30];
		int value_index;
		char *values_list_label[30];
} menu_time_t;

/* Shared menu state (defined in psp/menu.c). */
extern u16 *menu_bg;
extern int menu_cnt, menu_cnt2, menu_cnt3, pad_cnt, pad_cnt_acc, menu_panel_pos, menu_scrolling;
extern int menu_current_smoothing, menu_current_smoothing_icon;
extern int exit_menu, menu_modified, cheats_modified;
extern int cheats_first;
extern int cheats_nextpage_available;
extern u32 new_pad, old_pad;
extern int os9x_btn_positive_code;
extern int os9x_btn_negative_code;
extern const char *os9x_btn_positive_str;
extern const char *os9x_btn_negative_str;
extern char str_tmp[256];
extern char LastPath[256];
extern char os9x_viewfile_path[256];
extern char LaunchDir[256];
extern int os9x_language, os9x_timezone, os9x_daylsavings;
extern int os9x_lowbat, os9x_menumusic, os9x_menufx, os9x_osk;
extern int os9x_inputs[32], os9x_inputs_analog;
extern int os9x_hack, os9x_showpass, os9x_applyhacks, os9x_easy, os9x_fastsprite;
extern int os9x_BG0, os9x_BG1, os9x_BG2, os9x_BG3, os9x_OBJ;
extern uint32 g_ROMCRC32;
extern volatile int g_bLoop;
extern struct SCheatData Cheat;
extern IMAGE *bg_img;
extern int bg_img_mul, bg_img_num;
extern int snap;
extern long pg_drawframe;

/* Shared menu helpers (defined in psp/menu.c). */
void menu_basic(int selected);
void menu_alertmsg(const char *msg);
int menu_buildbg(void);
void show_bg(u16 *src);
void show_batteryinfo(void);
void show_usbinfo(void);
int scroll_message(char **msg_lines,int lines,int start_pos,int exit_only_at_end,char *title);

#endif /* SHADOWSNES_MENU_INTERNAL_H */
