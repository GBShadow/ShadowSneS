/*
 * menu_dialogs.c - Small menu action handlers (Phase 4B, T23).
 */
#include "menu_dialogs.h"
#include "menu_internal.h"
#ifndef HOST_TEST_BUILD
#include "psp.h"
#include "theme.h"
#include "filer.h"
#include "blitter.h"
#include "snes9x.h"
#include "cheats.h"
#include "psp_msg.h"
#include "homehook.h"
#include <string.h>
#include <stdio.h>
#endif

extern void S9xReset (void);
extern int os9x_savesram(void);
extern int os9x_savesnap(void);
extern void menu_startmusic(void);
extern void menu_stopmusic(void);
extern int os9x_S9Xsave(const char *ext);
extern int os9x_save(const char *ext);
extern int save_rom_settings(int game_crc32,const char *name);
extern char romPath[256];
extern char lastRom[256];
extern int os9x_screenLeft,os9x_screenTop,os9x_screenHeight,os9x_screenWidth;
extern int os9x_vsync,os9x_showfps,os9x_padindex,os9x_getnewfile;
extern int os9x_speedlimit,os9x_sndfreq,os9x_snesheight,os9x_forcepal_ntsc;
extern int os9x_autosavetimer,os9x_menumusic,os9x_menufx,os9x_menupadbeep,os9x_autostart,os9x_osk;
extern int os9x_lowbat,os9x_usballowed,os9x_fskipvalue,os9x_autofskip_MaxSkipFrames;
extern int os9x_apu_ratio,os9x_fpslimit,os9x_apuenabled,os9x_smoothing,os9x_softrendering,os9x_cpuclock;
extern int os9x_hack,os9x_showpass,os9x_applyhacks,os9x_easy,os9x_fastsprite;
extern int os9x_BG0,os9x_BG1,os9x_BG2,os9x_BG3,os9x_OBJ;
extern unsigned int os9x_gammavalue;
extern int os9x_render;
int menu_exitemu(char *mode){
	if (mode) {mode[0]=0;return 0;}

	if (!inputBox(s9xTYL_msg[ASK_EXIT])) return 0;
	StopSoundThread();
	S9xExit();
	return 1;
}

int menu_reset(char *mode){
	if (mode) {mode[0]=0;return 0;}
	if (!inputBox(s9xTYL_msg[MENU_GAME_CONFIRMRESET])) return 0;
	if (!os9x_lowbat) os9x_savesram();
  S9xReset();
  return 1;
}

int menu_browser(char *mode){
	if (mode) {mode[0]=0;return 0;}
	os9x_getnewfile=1;
	return 1;
}

int menu_snapshot(char *mode) {
	if (mode) {mode[0]=0;return 0;}
	msgBoxLines(s9xTYL_msg[MENU_MISC_SAVINGJPEG], 10);
	if (!os9x_lowbat) os9x_savesnap();
	return 0;
}

int menu_savedefaultsetting(char *mode){
	if (mode) {mode[0]=0;return 0;}

	msgBoxLines(s9xTYL_msg[MENU_GAME_SAVINGDEFAULTSETTINGS], 30);
	if (!os9x_lowbat) save_rom_settings(0,"default");
	return 0;
}


/* menu_time_t moved to features/menu/menu_internal.h */



/* menu_debug moved to features/menu/ */



/* menu_inputs moved to features/menu/ */


int menu_emulinput(char *mode){
	int retval=0;
	int to_exit=0;
	int new_value=os9x_padindex;

	if (mode) {
		sprintf(mode, s9xTYL_msg[MENU_CONTROLS_INPUT], new_value);
		return 0;
	}

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		sprintf(str_tmp, s9xTYL_msg[MENU_CONTROLS_INPUT], new_value);
		mh_printLimit(menu_panel_pos+5,104,479,272,str_tmp,COLOR_PIXEL_ACCENT);
    mh_printLimit(menu_panel_pos + 5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE], PANEL_TEXTCMD_COL);
    mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN,PANEL_BUTTONCMD_COL);
    mh_printLimit(menu_panel_pos + 5,142, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL);
    sprintf(str_tmp, SJIS_LEFT " %s              %s", os9x_btn_negative_str, os9x_btn_positive_str);
    mh_printLimit(menu_panel_pos+5,142,479,272,str_tmp,PANEL_BUTTONCMD_COL);

    if (to_exit) {
    	if (menu_panel_pos>=479) return 0;
    } else {
    	if (new_pad&(os9x_btn_negative_code|PSP_CTRL_LEFT)) {
    		os9x_beep1();
    		to_exit=1;
    		menu_cnt2=0;
    	} else if (new_pad&os9x_btn_positive_code) {
	    	os9x_beep1();
	    	to_exit=1;
	    	menu_cnt2=0;
	    	os9x_padindex=new_value;
	    }	else if (new_pad&PSP_CTRL_DOWN) {
    		if (new_value) {new_value--;MENU_CHGVAL();}
    	} else if (new_pad&PSP_CTRL_UP) {
	    	if (new_value<5) {new_value++;MENU_CHGVAL();}
    	}  else if (new_pad & PSP_CTRL_SELECT) {
					if (os9x_menumusic) {
						menu_stopmusic();
						menu_startmusic();
					}
			 } SNAPSHOT_CODE()
    }
    //swap screen
		pgScreenFlipV2();
	}
	return retval;
}
