/*
 * menu_options_audio_misc2.c - Menu music/fx/autostart/osk/autosave (Phase 4B, T22).
 */
#include "menu_options_audio_misc.h"
#include "menu_internal.h"

extern int os9x_cpuclock, os9x_apuenabled, os9x_sndfreq, os9x_apu_ratio;
extern int os9x_autosavesram, os9x_menumusic, os9x_menufx, os9x_menupadbeep;
extern int os9x_autostart, os9x_osk, os9x_autosavetimer;
extern int os9x_lowbat, os9x_usballowed, os9x_timezone, os9x_daylsavings;
extern void menu_startmusic(void);
extern void menu_stopmusic(void);
extern char str_tmp[256];
extern char LaunchDir[256];
extern volatile int g_bLoop;
extern IMAGE *bg_img;
extern int bg_img_mul,bg_img_num;
extern void show_background(int mul,int add);
extern void load_background(void);
extern unsigned long get_background_num(void);
extern int S9xInitSound (int mode, int stereo, int buffer_size);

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
#include "danzeff.h"
#include "menu_music.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#endif

int menu_autosaveUpdSRAM(char *mode){
	MENU_ONOFF(os9x_autosavesram)
}
int menu_menumusic(char *mode) {
	if (mode) {
		if (!os9x_menumusic) strcpy(mode, s9xTYL_msg[MENU_NO]);
		else if (os9x_menumusic==1) strcpy(mode, s9xTYL_msg[MENU_MISC_BGMUSIC_RAND]);
		else strcpy(mode, s9xTYL_msg[MENU_MISC_BGMUSIC_ORDER]);
		return 0;
	}

	int retval=0;
	int to_exit=0;
	int new_value=os9x_menumusic;

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		if (!new_value) strcpy(str_tmp, s9xTYL_msg[MENU_NO]);
		else if (new_value==1) strcpy(str_tmp, s9xTYL_msg[MENU_MISC_BGMUSIC_RAND]);
		else strcpy(str_tmp, s9xTYL_msg[MENU_MISC_BGMUSIC_ORDER]);

		mh_printLimit(menu_panel_pos+5,104,479,272,str_tmp,COLOR_PIXEL_ACCENT);
		mh_printLimit(menu_panel_pos + 5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE], PANEL_TEXTCMD_COL);
		mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN,PANEL_BUTTONCMD_COL);
		mh_printLimit(menu_panel_pos + 5, 142, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL);
		sprintf(str_tmp, SJIS_LEFT " %s              %s", os9x_btn_negative_str, os9x_btn_positive_str);
		mh_printLimit(menu_panel_pos+5,142,479,272,str_tmp,PANEL_BUTTONCMD_COL);

		if (to_exit) {
			if (menu_panel_pos>=479) return 0;
		} else {
			if (new_pad&(os9x_btn_negative_code|PSP_CTRL_LEFT)) {
				os9x_beep1();
				to_exit=1;
				menu_cnt2=0;
			} else if (new_pad&(os9x_btn_positive_code)) {
				os9x_beep1();
				to_exit=1;
				menu_cnt2=0;
				os9x_menumusic=new_value;
			} else if (new_pad&PSP_CTRL_DOWN) {
				if (!new_value) new_value=2;
				else new_value--;
				MENU_CHGVAL();
			} else if (new_pad&PSP_CTRL_UP) {
				if (new_value==2) new_value=0;
				else new_value++;
				MENU_CHGVAL();
			}  else if (new_pad & PSP_CTRL_SELECT) {
				if (os9x_menumusic) {
					menu_stopmusic();
					menu_startmusic();
				}
			} SNAPSHOT_CODE()
		}
		/*swap screen*/
		pgScreenFlipV2();
	}
	return retval;
}
int menu_menufx(char *mode) {
	MENU_ONOFF(os9x_menufx)
}
int menu_menupadbeep(char *mode) {
	MENU_ONOFF(os9x_menupadbeep)
}
int menu_autostart(char *mode) {
	MENU_ONOFF(os9x_autostart)
}
int menu_osk(char *mode) {
	int retval=0;
	int to_exit=0;
	int new_value=os9x_osk;
	if (mode) {
		strcpy(mode, s9xTYL_msg[os9x_osk ? MENU_MISC_OSK_DANZEFF : MENU_MISC_OSK_OFFICIAL]);
		return 0;
	}
	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		mh_printLimit(menu_panel_pos + 5, 104, 479, 272, s9xTYL_msg[new_value ? MENU_MISC_OSK_DANZEFF : MENU_MISC_OSK_OFFICIAL], 31 | (24 << 5) | (24 << 10));
		mh_printLimit(menu_panel_pos + 5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE], PANEL_TEXTCMD_COL);
		mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN,PANEL_BUTTONCMD_COL);
		mh_printLimit(menu_panel_pos + 5, 142, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL);
		sprintf(str_tmp, SJIS_LEFT " %s              %s", os9x_btn_negative_str, os9x_btn_positive_str);
		mh_printLimit(menu_panel_pos+5,142,479,272,str_tmp,PANEL_BUTTONCMD_COL);

		if (to_exit) {
			if (menu_panel_pos>=479) return 0;
		} else {
			if (new_pad&(os9x_btn_negative_code|PSP_CTRL_LEFT)) {
				os9x_beep1();
				to_exit=1;
				menu_cnt2=0;
			} else if (new_pad&(os9x_btn_positive_code)) {
				os9x_beep1();
				to_exit=1;
				menu_cnt2=0;
				if (os9x_osk==0 && new_value==1)
					danzeff_load16(LaunchDir);
				else if (os9x_osk==1 && new_value==0)
					danzeff_free();
				os9x_osk=new_value;
			} else if (new_pad&PSP_CTRL_DOWN) {
				switch (new_value) {
					case 0:break;
					case 1:new_value=0;MENU_CHGVAL();break;
				}
			} else if (new_pad&PSP_CTRL_UP) {
				switch (new_value) {
					case 1:break;
					case 0:new_value=1;MENU_CHGVAL();break;
				}
			}  else if (new_pad & PSP_CTRL_SELECT) {
				if (os9x_menumusic) {
					menu_stopmusic();
					menu_startmusic();
				}
			} SNAPSHOT_CODE()
		}
    /*swap screen*/
		pgScreenFlipV2();
	}
	return retval;
}
int menu_autosavetimer(char *mode){
	int retval=0;
	int to_exit=0;
	int new_value=os9x_autosavetimer;
	if (mode) {
		if (os9x_autosavetimer) sprintf(mode, s9xTYL_msg[MENU_STATE_AUTOSAVETIMER], os9x_autosavetimer);
		else sprintf(mode, s9xTYL_msg[MENU_STATE_AUTOSAVETIMER_OFF]);
		return 0;
	}

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		if (new_value) sprintf(str_tmp, s9xTYL_msg[MENU_STATE_AUTOSAVETIMER], new_value);
		else sprintf(str_tmp, s9xTYL_msg[MENU_STATE_AUTOSAVETIMER_OFF]);
		mh_printLimit(menu_panel_pos+5,104,479,272,str_tmp,COLOR_PIXEL_ACCENT);
    mh_printLimit(menu_panel_pos+5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE], PANEL_TEXTCMD_COL);
    mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN,PANEL_BUTTONCMD_COL);
    mh_printLimit(menu_panel_pos + 5, 142, 479, 272, s9xTYL_msg[MENU_DEFAULT_VALUE], PANEL_TEXTCMD_COL);
    mh_printLimit(menu_panel_pos+5,142,479,272,SJIS_TRIANGLE ,PANEL_BUTTONCMD_COL);
    mh_printLimit(menu_panel_pos + 5, 154, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL);
    sprintf(str_tmp, SJIS_LEFT " %s              %s", os9x_btn_negative_str, os9x_btn_positive_str);
    mh_printLimit(menu_panel_pos+5,154,479,272,str_tmp,PANEL_BUTTONCMD_COL);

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
	    	os9x_autosavetimer=new_value;
	    } else if (new_pad&PSP_CTRL_DOWN) {
    		if (new_value) {new_value--;MENU_CHGVAL();}
    	} else if (new_pad&PSP_CTRL_UP) {
	    	if (new_value<5) {new_value++;MENU_CHGVAL();}
    	} else if (new_pad&PSP_CTRL_TRIANGLE) {
    		new_value=0;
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

int menu_swapbg(char *mode) {
	if (mode) {
		if (bg_img) sprintf(mode,"%d",bg_img_num + 1);
		else strcpy(mode, s9xTYL_msg[MENU_MUSIC_SWAPBG_NODATA]);
		return 0;
	}
	if (!bg_img) return 0;

	int new_value=bg_img_num;
	int retval=0;
	int to_exit=0;
	int bg_count = get_background_num();
	if (bg_count <= 0) return 0;
	unsigned long limit = (unsigned long)(bg_count - 1);

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		sprintf(str_tmp,"%d",new_value + 1);
		mh_printLimit(menu_panel_pos+5,104,479,272,str_tmp,COLOR_PIXEL_ACCENT);
		mh_printLimit(menu_panel_pos + 5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE_WITH_FAST], PANEL_TEXTCMD_COL);
		mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN "                L,R",PANEL_BUTTONCMD_COL);
		mh_printLimit(menu_panel_pos + 5, 142, 479, 272, s9xTYL_msg[MENU_MISC_SWAPBG_RAND], PANEL_TEXTCMD_COL);
		mh_printLimit(menu_panel_pos+5,142,479,272,SJIS_TRIANGLE ,PANEL_BUTTONCMD_COL);
		mh_printLimit(menu_panel_pos + 5, 154, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL);
		sprintf(str_tmp, SJIS_LEFT " %s              %s", os9x_btn_negative_str, os9x_btn_positive_str);
		mh_printLimit(menu_panel_pos+5,154,479,272,str_tmp,PANEL_BUTTONCMD_COL);

		if (to_exit) {
			if (menu_panel_pos>=479) return 0;
		} else {
		if (new_pad&(os9x_btn_negative_code|PSP_CTRL_LEFT)) {
			os9x_beep1();
			to_exit=1;
			menu_cnt2=0;
		} else if (new_pad&os9x_btn_positive_code) {
			os9x_beep1();
			if (bg_img) {
				free(bg_img->pixels);
				free(bg_img);
				bg_img=NULL;
				bg_img_num=new_value;
				load_background();
				menu_buildbg();
			}
			to_exit=1;
			menu_cnt2=0;
		} else if (new_pad&PSP_CTRL_DOWN) {
			if (new_value<=0) new_value=limit;
			else new_value--;
			MENU_CHGVAL();
		} else if (new_pad&PSP_CTRL_UP) {
			if (new_value>=limit) new_value=0;
			else new_value++;
			MENU_CHGVAL();
		} else if (new_pad&PSP_CTRL_LTRIGGER) {
			if (new_value>9) new_value-=8;
    			else new_value=0;
			MENU_CHGVAL();
		} else if (new_pad&PSP_CTRL_RTRIGGER) {
			if (new_value<limit-8) new_value+=8;
			else new_value=limit;
			MENU_CHGVAL();
		} else if (new_pad&PSP_CTRL_TRIANGLE) {
			os9x_beep1();
			if (bg_img) {
				free(bg_img->pixels);
				free(bg_img);
				bg_img=NULL;
				bg_img_num=-1;
				load_background();
				menu_buildbg();
			}
			to_exit=1;
			menu_cnt2=0;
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
