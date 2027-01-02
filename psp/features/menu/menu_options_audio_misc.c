/*
 * menu_options_audio_misc.c - Audio/clock/battery/usb options (Phase 4B, T22).
 */
#include "menu_options_audio_misc.h"
#include "menu_internal.h"

extern int os9x_cpuclock, os9x_apuenabled, os9x_sndfreq, os9x_apu_ratio, os9x_audio_volume;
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
#include "menu_music.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#endif

void show_batteryinfo()
{
	static int update_infos = 0;
	static char bat_info[128];

	struct tm *tsys;
	time_t cur_time;
	char lifeTimeStr[32], tempStr[32];
	int lifeTime, temp;

	if (!((update_infos >> 3) & 1)) {
		//get current time using 32-bit SceKernelTimeval to avoid 64-bit time_t upper-half garbage
		SceKernelTimeval tv = {0, 0};
		sceKernelLibcGettimeofday(&tv, NULL);
		cur_time = (time_t)tv.tv_sec;
		cur_time += os9x_timezone * 60 + os9x_daylsavings * 3600;
		tsys = localtime(&cur_time);
		if (!tsys) {
			bat_info[0] = 0;
		} else if (scePowerIsBatteryExist()) {
			//if exists battery, gather infos
			lifeTime = scePowerGetBatteryLifeTime();
			if (lifeTime > 0)
				snprintf(lifeTimeStr, sizeof(lifeTimeStr), s9xTYL_msg[MENU_TITLE_GENERIC_BAT_TIME],
					lifeTime / 60, lifeTime % 60);
			else
				lifeTimeStr[0] = 0;

			temp = scePowerGetBatteryTemp();
			if (temp > 0)
				snprintf(tempStr, sizeof(tempStr), s9xTYL_msg[MENU_TITLE_GENERIC_BAT_TEMP], temp);
			else
				tempStr[0] = 0;

			snprintf(bat_info, sizeof(bat_info), "%02d%c%02d %s:%s%s%s %02d%%%s%s",
				tsys->tm_hour, (tsys->tm_sec & 1 ? ':' : ' '), tsys->tm_min,
				s9xTYL_msg[MENU_TITLE_GENERIC_BAT],
				(scePowerIsPowerOnline() ? s9xTYL_msg[MENU_TITLE_GENERIC_BAT_PLG] : ""),
				(scePowerIsBatteryCharging() ? s9xTYL_msg[MENU_TITLE_GENERIC_BAT_CHRG] : ""),
				(scePowerIsLowBattery() ? s9xTYL_msg[MENU_TITLE_GENERIC_BAT_LOW] : ""),
				scePowerGetBatteryLifePercent(),
				lifeTimeStr, tempStr);
		} else
			snprintf(bat_info, sizeof(bat_info), "%02d%c%02d",
				tsys->tm_hour, (tsys->tm_sec & 1 ? ':' : ' '), tsys->tm_min);
	}

	update_infos++;
	{
		unsigned short bat_col = COLOR_PIXEL_MUTED;
		if (scePowerIsBatteryCharging()) bat_col = COLOR_PIXEL_OK;
		else if (scePowerIsLowBattery()) bat_col = COLOR_PIXEL_DANGER;
		mh_print(479 - strlen(bat_info) * 6, 0, bat_info, bat_col);
	}
}

void show_usbinfo(void){
#ifndef FW3X
	static int update_infos=0;
	static int state=0;

	if (!os9x_usballowed) return;

	if ( !((update_infos>>3)&1) ) {
		state=sceUsbGetState();
	}
	update_infos++;
	// Display USB Connection Status
	if ((state&PSP_USB_CONNECTION_ESTABLISHED)==PSP_USB_CONNECTION_ESTABLISHED) {
		mh_print(240,0,"USB",(8<<0)|(31<<5)|(8<<10));
	} else {
		mh_print(240,0,"USB",(31<<0)|(8<<5)|(8<<10));
	}
#endif
}

/////////////////////////////////////////
/////////////////////////////////////////
int menu_clockspeed(char *mode) {
	int retval=0;
	int to_exit=0;
	int new_value=os9x_cpuclock;

	if (mode) {sprintf(mode,"%dMHz",os9x_cpuclock);return 0;}

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

    sprintf(str_tmp,"%dMHz",new_value);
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
	    	os9x_cpuclock=new_value;
	    } else if (new_pad&PSP_CTRL_DOWN) {
	    	switch (new_value) {
	    		case 222:break;
	    		case 266:new_value=222;MENU_CHGVAL();break;
	    		case 300:new_value=266;MENU_CHGVAL();break;
	    		case 333:new_value=300;MENU_CHGVAL();break;
	    	}
	    } else if (new_pad&PSP_CTRL_UP) {
	    	switch (new_value) {
	    		case 333:break;
	    		case 300:new_value=333;break;
	    		case 266:new_value=300;MENU_CHGVAL();break;
	    		case 222:new_value=266;MENU_CHGVAL();break;
	    	}
	    } else if (new_pad & PSP_CTRL_SELECT) {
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
int menu_soundmode(char *mode) {
	int retval=0;
	int to_exit=0;
	int oldmode;
	int new_value=os9x_apuenabled;

	if (mode) {
		switch (os9x_apuenabled) {
			case 0:
				sprintf(mode, s9xTYL_msg[MENU_SOUND_MODE_NOTEMUL]);
				break;
			case 1:
				sprintf(mode, s9xTYL_msg[MENU_SOUND_MODE_EMULOFF]);
				break;
			case 2:
				sprintf(mode, s9xTYL_msg[MENU_SOUND_MODE_EMULON]);
				break;
		}
		return 0;
	}

	menu_panel_pos=479;
	menu_cnt2=0;

	oldmode=new_value;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		if ( ((!oldmode)&&new_value) || (oldmode&&(!new_value)) ) {
			menu_alertmsg(s9xTYL_msg[MENU_STATUS_GENERIC_NEEDRESET]);
		}

		switch (new_value) {
			case 0:
				sprintf(str_tmp, s9xTYL_msg[MENU_SOUND_MODE_NOTEMUL]);
				break;
			case 1:
				sprintf(str_tmp, s9xTYL_msg[MENU_SOUND_MODE_EMULOFF]);
				break;
			case 2:
				sprintf(str_tmp, s9xTYL_msg[MENU_SOUND_MODE_EMULON]);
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
    	}else if (new_pad&os9x_btn_positive_code) {
	    	os9x_beep1();
	    	to_exit=1;
	    	menu_cnt2=0;
	    	os9x_apuenabled=new_value;
	    } else if (new_pad&PSP_CTRL_DOWN) {
    		if (new_value) {new_value--;MENU_CHGVAL();}
    	} else if (new_pad&PSP_CTRL_UP) {
	    	if (new_value<2) {new_value++;MENU_CHGVAL();}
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
int menu_soundfreq(char *mode){
	int retval=0;
	int to_exit=0;
	int new_value=os9x_sndfreq;
	if (mode) {
		sprintf(mode,"%dHz",os9x_sndfreq);
		return 0;
	}

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		sprintf(str_tmp,"%dHz",new_value);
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
	    	os9x_sndfreq=new_value;
	    } else if (new_pad&PSP_CTRL_DOWN) {
    		switch (new_value) {
    			case 11025:break;
    			case 22050:new_value=11025;MENU_CHGVAL();break;
    			case 33075:new_value=22050;MENU_CHGVAL();break;
    			case 44100:new_value=33075;MENU_CHGVAL();break;
    		}
    	} else if (new_pad&PSP_CTRL_UP) {
	    	switch (new_value) {
    			case 44100:break;
    			case 33075:new_value=44100;MENU_CHGVAL();break;
    			case 22050:new_value=33075;MENU_CHGVAL();break;
    			case 11025:new_value=22050;MENU_CHGVAL();break;
    		}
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
int menu_apuratio(char *mode) {
	int retval=0;
	int to_exit=0;
	int new_value=os9x_apu_ratio;
	if (mode) {
		sprintf(mode,"%.2f%%",(float)os9x_apu_ratio*100.0f/256.0f);
		return 0;
	}

	menu_panel_pos=479;
	menu_cnt2=0;
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		sprintf(str_tmp,"%.2f%%",(float)new_value*100.0f/256.0f);

		mh_printLimit(menu_panel_pos+5,104,479,272,str_tmp,COLOR_PIXEL_ACCENT);
    mh_printLimit(menu_panel_pos+5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE_WITH_FAST], PANEL_TEXTCMD_COL);
    mh_printLimit(menu_panel_pos+5,130,479,272,SJIS_UP " " SJIS_DOWN "                L,R",PANEL_BUTTONCMD_COL);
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
	    	os9x_apu_ratio=new_value;
	    } else if (new_pad&PSP_CTRL_DOWN) {
    		if (new_value>16) {new_value--;MENU_CHGVAL();}
    	} else if (new_pad&PSP_CTRL_UP) {
	    	if (new_value<512) {new_value++;MENU_CHGVAL();}
    	} else if (new_pad&PSP_CTRL_LTRIGGER) {
    		if (new_value>16) {new_value-=16;MENU_CHGVAL();}
    		if (new_value<16) {new_value=16;}
    	} else if (new_pad&PSP_CTRL_RTRIGGER) {
	    	if (new_value<512) {new_value+=16;MENU_CHGVAL();}
	    	if (new_value>512) {new_value=512;}
    	}  else if (new_pad&PSP_CTRL_TRIANGLE) {
	    	new_value=256;
    	} else if (new_pad & PSP_CTRL_SELECT) {
					if (os9x_menumusic) {
						menu_stopmusic();
						menu_startmusic();
					}
			 }  SNAPSHOT_CODE()
    }
    //swap screen
		pgScreenFlipV2();
	}
	return retval;
}

int menu_soundvolume(char *mode) {
	int retval = 0;
	int to_exit = 0;
	int new_value = os9x_audio_volume;
	if (mode) {
		sprintf(mode, "%d%%", os9x_audio_volume);
		return 0;
	}
	menu_panel_pos = 479;
	menu_cnt2 = 0;
	for (;;) {
		menu_basic(2 + to_exit);
		if (!g_bLoop) { retval = 1; break; }
		sprintf(str_tmp, "%d%%", new_value);
		mh_printLimit(menu_panel_pos + 5, 104, 479, 272, str_tmp, COLOR_PIXEL_ACCENT);
		mh_printLimit(menu_panel_pos + 5, 130, 479, 272, s9xTYL_msg[MENU_CHANGE_VALUE], PANEL_TEXTCMD_COL);
		mh_printLimit(menu_panel_pos + 5, 130, 479, 272, SJIS_UP " " SJIS_DOWN, PANEL_BUTTONCMD_COL);
		mh_printLimit(menu_panel_pos + 5, 142, 479, 272, s9xTYL_msg[MENU_CANCEL_VALIDATE], PANEL_TEXTCMD_COL);
		sprintf(str_tmp, SJIS_LEFT " %s              %s", os9x_btn_negative_str, os9x_btn_positive_str);
		mh_printLimit(menu_panel_pos + 5, 142, 479, 272, str_tmp, PANEL_BUTTONCMD_COL);
		if (to_exit) {
			if (menu_panel_pos >= 479) return 0;
		} else {
			if (new_pad & (os9x_btn_negative_code | PSP_CTRL_LEFT)) {
				os9x_beep1();
				to_exit = 1;
				menu_cnt2 = 0;
			} else if (new_pad & os9x_btn_positive_code) {
				os9x_beep1();
				to_exit = 1;
				menu_cnt2 = 0;
				os9x_audio_volume = new_value;
			} else if (new_pad & PSP_CTRL_DOWN) {
				if (new_value > 0) { new_value -= 10; if (new_value < 0) new_value = 0; MENU_CHGVAL(); }
			} else if (new_pad & PSP_CTRL_UP) {
				if (new_value < 100) { new_value += 10; if (new_value > 100) new_value = 100; MENU_CHGVAL(); }
			} else if (new_pad & PSP_CTRL_TRIANGLE) {
				new_value = 100;
			} else if (new_pad & PSP_CTRL_SELECT) {
				if (os9x_menumusic) { menu_stopmusic(); menu_startmusic(); }
			} SNAPSHOT_CODE()
		}
		pgScreenFlipV2();
	}
	return retval;
}
