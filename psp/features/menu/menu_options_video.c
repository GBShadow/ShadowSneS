/*
 * menu_options_video.c - Video mode/engine toggles (Phase 4B, T22).
 */
#include "menu_options_video.h"
#include "menu_internal.h"

extern int os9x_showfps, os9x_smoothing, os9x_speedlimit, os9x_vsync, os9x_forcepal_ntsc;
extern int os9x_render, os9x_softrendering, os9x_hack, os9x_easy, os9x_fastsprite;
extern int os9x_BG0, os9x_BG1, os9x_BG2, os9x_BG3, os9x_OBJ, os9x_showpass, os9x_applyhacks;
extern int os9x_screenLeft, os9x_screenTop, os9x_screenHeight, os9x_screenWidth;
extern unsigned int os9x_gammavalue;
extern int os9x_fskipvalue, os9x_autofskip_MaxSkipFrames, os9x_fpslimit;
extern int os9x_snesheight;
extern void blit_reinit(void);
extern void guClear(int w,int h);
extern void guDrawBuffer(u16 *src,int src_w,int src_h,int src_pitch,int dst_w,int dst_h);
extern char str_tmp[256];
extern volatile int g_bLoop;

#ifndef HOST_TEST_BUILD
#include "psp.h"
#include "theme.h"
#include "filer.h"
#include "homehook.h"
#include "menu_fx.h"
#include "blitter.h"
#include "img_jpeg.h"
#include "unzip.h"
#include "snes9x.h"
#include "cheats.h"
#include "os9xZ_openspc.h"
#include "psp_msg.h"
#include "menu_music.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#endif

int menu_showfps(char *mode){
	MENU_ONOFF(os9x_showfps)
}

int menu_smoothing(char *mode){
	MENU_ONOFF(os9x_smoothing)
}

int menu_speedlimit(char *mode){
	MENU_ONOFF(os9x_speedlimit)
}

int menu_vsync(char *mode){
	MENU_ONOFF(os9x_vsync)
}

int menu_palntsc(char *mode){
	MENU_ONOFF(os9x_forcepal_ntsc)
}
int menu_videomode(char *mode) {
	int retval=0;
	int to_exit=0;
	int new_value=os9x_render;
	if (mode) {
			switch (os9x_render) {
			case 0:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_MODE_1_1]);
				break;
			case 1:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_MODE_ZOOM_FIT]);
				break;
			case 2:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_MODE_ZOOM_4_3RD]);
				break;
			case 3:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_MODE_ZOOM_WIDE]);
				break;
			case 4:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_MODE_FULLSCREEN]);
				break;
			case 5:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_MODE_FULLSCREEN_CLIPPED]);
				break;
		}
		return 0;
	}

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		switch (new_value) {
			case 0:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_MODE_1_1]);
				break;
			case 1:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_MODE_ZOOM_FIT]);
				break;
			case 2:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_MODE_ZOOM_4_3RD]);
				break;
			case 3:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_MODE_ZOOM_WIDE]);
				break;
			case 4:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_MODE_FULLSCREEN]);
				break;
			case 5:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_MODE_FULLSCREEN_CLIPPED]);
				break;
		}

    mh_printLimit(menu_panel_pos+5,104,479,272,str_tmp,COLOR_PIXEL_ACCENT);
    mh_printLimit(menu_panel_pos+5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE], PANEL_TEXTCMD_COL);
    mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN,PANEL_BUTTONCMD_COL);
    mh_printLimit(menu_panel_pos+5, 142, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL);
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
	    	os9x_render=new_value;
	    } else if (new_pad&PSP_CTRL_DOWN) {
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
int menu_engine(char *mode) {
	int retval=0;
	int to_exit=0;
	int new_value=os9x_softrendering;
	if (mode) {
		switch (os9x_softrendering) {
			case 0:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_ENGINE_APPROX]);
				break;
			case 1:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_ENGINE_ACCUR]);
				break;
			case 2:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_ENGINE_ACCEL]);
				break;
			case 3:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_ENGINE_ACCEL_ACCUR]);
				break;
			case 4:
				sprintf(mode, s9xTYL_msg[MENU_VIDEO_ENGINE_ACCEL_APPROX]);
				break;
		}
		return 0;
	}

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		switch (new_value) {
			case 0:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_ENGINE_APPROX]);
				break;
			case 1:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_ENGINE_ACCUR]);
				break;
			case 2:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_ENGINE_ACCEL]);
				break;
			case 3:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_ENGINE_ACCEL_ACCUR]);
				break;
			case 4:
				sprintf(str_tmp, s9xTYL_msg[MENU_VIDEO_ENGINE_ACCEL_APPROX]);
				break;
		}

    mh_printLimit(menu_panel_pos+5,104,479,272,str_tmp,COLOR_PIXEL_ACCENT);
    mh_printLimit(menu_panel_pos+5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE], PANEL_TEXTCMD_COL);
    mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN,PANEL_BUTTONCMD_COL);
    mh_printLimit(menu_panel_pos+5, 142, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL);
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
	    	os9x_softrendering=new_value;
	    } else if (new_pad&PSP_CTRL_DOWN) {
    		if (new_value) {new_value--;MENU_CHGVAL();}
    	} else if (new_pad&PSP_CTRL_UP) {
	    	if (new_value<4) {new_value++;MENU_CHGVAL();}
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
