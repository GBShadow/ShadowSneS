/*
 * menu_shell.c - Menu shell: table + root_menu (Phase 4B, T23).
 */
#include "menu_shell.h"
#include "menu_internal.h"
#ifndef HOST_TEST_BUILD
#include "psp.h"
#include "theme.h"
#include "filer.h"
#include "homehook.h"
#include "menu_fx.h"
#include "blitter.h"
#include "img_jpeg.h"
#include "snes9x.h"
#include "cheats.h"
#include "os9xZ_openspc.h"
#include "psp_msg.h"
#include "imageio.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#endif

#include "features/menu/menu_fileviewer.h"
#include "features/menu/menu_music.h"
#include "features/menu/menu_about.h"
#include "features/menu/menu_debug.h"
#include "features/menu/menu_inputs.h"
#include "features/menu/menu_cheats.h"
#include "features/menu/menu_state_browser.h"
#include "features/menu/menu_options_video.h"
#include "features/menu/menu_options_audio_misc.h"
#include "features/menu/menu_dialogs.h"

/* Externs for shared menu state defined in menu_shell_ui.c */
extern u16 *menu_bg;
extern int exit_menu,menu_modified,cheats_modified;
extern int cheats_first;
extern int cheats_nextpage_available;
extern int menu_cnt,menu_cnt2,menu_cnt3,pad_cnt,pad_cnt_acc,menu_panel_pos,menu_scrolling;
extern int menu_current_smoothing,menu_current_smoothing_icon;
extern int snap;
extern uint32 g_ROMCRC32;
extern int menu_current_xmb_index;
extern int menu_current_xmb_index_entry[];

extern volatile int g_bSleep,g_bLoop;
extern IMAGE *bg_img;
extern int bg_img_mul,bg_img_num;
extern long pg_drawframe;
extern int os9x_lowbat,os9x_menumusic,os9x_menufx;
extern int os9x_timezone,os9x_daylsavings;
extern int os9x_btn_positive_code,os9x_btn_negative_code;
extern const char *os9x_btn_positive_str;
extern const char *os9x_btn_negative_str;
extern char LaunchDir[256];
extern char romPath[256];
extern char lastRom[256];
extern char LastPath[256];
extern char str_tmp[256];
extern char os9x_viewfile_path[256];
extern struct SCheatData Cheat;
extern void os9x_savecheats();
extern int os9x_savesram();
extern int os9x_getstate(char *ext,char *str_time);
extern int os9x_savesnap();
extern int save_rom_settings(int game_crc32,const char *name);

#include "features/menu/menu_shell.h"

menu_xmb_icon_t menu_xmb_icons[MENU_XMB_ICONS_NB]={
	{0,0,0,4,MENU_ICONS_GAME},
	{1,0,0,7,MENU_ICONS_LOADSAVE},
	{2,0,0,2,MENU_ICONS_CONTROLS},
	{3,0,0,11,MENU_ICONS_VIDEO},
	{4,0,0,4,MENU_ICONS_SOUND},
	{5,0,0,10,MENU_ICONS_MISC},
	{6,0,0,10,MENU_ICONS_CHEATS},
	{7,0,0,2,MENU_ICONS_ABOUT},
};

int menu_current_xmb_index=0;
int menu_current_xmb_index_entry[MENU_XMB_ICONS_NB]={0,0,0,0,0,0,0,0};
menu_xmb_entry_t menu_xmb_entries[MENU_XMB_ENTRIES_NB]={
	// GAME
	{0,0,menu_browser,MENU_ICONS_GAME_NEW,0},
	{0,1,menu_reset,MENU_ICONS_GAME_RESET,0},
	{0,2,menu_savedefaultsetting,MENU_ICONS_GAME_DEFAULTSETTINGS,MENU_ICONS_GAME_DEFAULTSETTINGS_HELP},
	{0,3,menu_exitemu,MENU_ICONS_GAME_EXIT,0},
	// LOAD/SAVE
	{1,0,menu_loadstate,MENU_ICONS_LOADSAVE_LOADSTATE,MENU_ICONS_LOADSAVE_LOADSTATE_HELP},
	{1,1,menu_savestate,MENU_ICONS_LOADSAVE_SAVESTATE,MENU_ICONS_LOADSAVE_SAVESTATE_HELP},
	{1,2,menu_deletestate,MENU_ICONS_LOADSAVE_DELETESTATE,MENU_ICONS_LOADSAVE_DELETESTATE_HELP},
	{1,3,menu_importstate,MENU_ICONS_LOADSAVE_IMPORTSTATE,MENU_ICONS_LOADSAVE_IMPORTSTATE_HELP},
	{1,4,menu_exportS9Xstate,MENU_ICONS_LOADSAVE_EXPORTS9XSTATE,MENU_ICONS_LOADSAVE_EXPORTS9XSTATE_HELP},
	{1,5,menu_autosavetimer,MENU_ICONS_LOADSAVE_AUTOSAVETIMER,MENU_ICONS_LOADSAVE_AUTOSAVETIMER_HELP},
	{1,6,menu_autosaveUpdSRAM,MENU_ICONS_LOADSAVE_AUTOSRAM,MENU_ICONS_LOADSAVE_AUTOSRAM_HELP},

	// CONTROLS
	{2,0,show_inputsmenu,MENU_ICONS_CONTROLS_REDEFINE,MENU_ICONS_CONTROLS_REDEFINE_HELP},
	{2,1,menu_emulinput,MENU_ICONS_CONTROLS_INPUT,MENU_ICONS_CONTROLS_INPUT_HELP},
	// VIDEO OPTIONS
	{3,0,menu_engine,MENU_ICONS_VIDEO_ENGINE,MENU_ICONS_VIDEO_ENGINE_HELP},
	{3,1,menu_videomode,MENU_ICONS_VIDEO_MODE,MENU_ICONS_VIDEO_MODE_HELP},
	{3,2,menu_smoothing,MENU_ICONS_VIDEO_SMOOTHING,MENU_ICONS_VIDEO_SMOOTHING_HELP},
	{3,3,menu_speedlimit,MENU_ICONS_VIDEO_SLIMITONOFF,MENU_ICONS_VIDEO_SLIMITONOFF_HELP},
	{3,4,menu_fpslimit,MENU_ICONS_VIDEO_SLIMITVALUE,MENU_ICONS_VIDEO_SLIMITVALUE_HELP},
	{3,5,menu_fskip,MENU_ICONS_VIDEO_FSKIP,MENU_ICONS_VIDEO_FSKIP_HELP},
	{3,6,menu_vsync,MENU_ICONS_VIDEO_VSYNC,MENU_ICONS_VIDEO_VSYNC_HELP},
	{3,7,menu_palntsc,MENU_ICONS_VIDEO_PALASNTSC,MENU_ICONS_VIDEO_PALASNTSC_HELP},
	{3,8,menu_gamma,MENU_ICONS_VIDEO_GAMMA,MENU_ICONS_VIDEO_GAMMA_HELP},
	{3,9,menu_screencalibrate,MENU_ICONS_VIDEO_SCRCALIB,MENU_ICONS_VIDEO_SCRCALIB_HELP},
	{3,10,menu_showfps,MENU_ICONS_VIDEO_SHOWFPS,MENU_ICONS_VIDEO_SHOWFPS_HELP},
	// SOUND OPTIONS
	{4,0,menu_soundmode,MENU_ICONS_SOUND_MODE,MENU_ICONS_SOUND_MODE_HELP},
	{4,1,menu_soundfreq,MENU_ICONS_SOUND_FREQ,MENU_ICONS_SOUND_FREQ_HELP},
	{4,2,menu_soundvolume,MENU_ICONS_SOUND_VOLUME,MENU_ICONS_SOUND_VOLUME_HELP},
	{4,3,menu_apuratio,MENU_ICONS_SOUND_APURATIO,MENU_ICONS_SOUND_APURATIO_HELP},
	// MISC OPTIONS
	{5,0,menu_clockspeed,MENU_ICONS_MISC_PSPCLOCK,MENU_ICONS_MISC_PSPCLOCK_HELP},
	{5,1,menu_viewfile,MENU_ICONS_MISC_FILEVIEWER,MENU_ICONS_MISC_FILEVIEWER_HELP},
	{5,2,show_debugmenu,MENU_ICONS_MISC_HACKDEBUG,MENU_ICONS_MISC_HACKDEBUG_HELP},
	{5,3,menu_snapshot,MENU_ICONS_MISC_SNAPSHOT,MENU_ICONS_MISC_SNAPSHOT_HELP},
	{5,4,menu_swapbg,MENU_ICONS_MISC_SWAPBG,MENU_ICONS_MISC_SWAPBG_HELP},
	{5,5,menu_menumusic,MENU_ICONS_MISC_BGMUSIC,MENU_ICONS_MISC_BGMUSIC_HELP},
	{5,6,menu_menufx,MENU_ICONS_MISC_BGFX,MENU_ICONS_MISC_BGFX_HELP},
	{5,7,menu_menupadbeep,MENU_ICONS_MISC_PADBEEP,MENU_ICONS_MISC_PADBEEP_HELP},
	{5,8,menu_autostart,MENU_ICONS_MISC_AUTOSTART,MENU_ICONS_MISC_AUTOSTART_HELP},
	{5,9,menu_osk,MENU_ICONS_MISC_OSK,MENU_ICONS_MISC_OSK_HELP},
	// CHEATS
	{6,0,menu_addRAWcode,MENU_ICONS_CHEATS_ADDRAW,MENU_ICONS_CHEATS_ADDRAW_HELP},
	{6,1,menu_addGGcode,MENU_ICONS_CHEATS_ADDGG,MENU_ICONS_CHEATS_ADDGG_HELP},
	{6,2,menu_addPARcode,MENU_ICONS_CHEATS_ADDPAR,MENU_ICONS_CHEATS_ADDPAR_HELP},
	{6,3,menu_addGFcode,MENU_ICONS_CHEATS_ADDGF,MENU_ICONS_CHEATS_ADDGF_HELP},
	{6,4,menu_disablecode,MENU_ICONS_CHEATS_DISABLE,MENU_ICONS_CHEATS_DISABLE_HELP},
	{6,5,menu_disableallcodes,MENU_ICONS_CHEATS_DISABLEALL,MENU_ICONS_CHEATS_DISABLEALL_HELP},
	{6,6,menu_enablecode,MENU_ICONS_CHEATS_ENABLE,MENU_ICONS_CHEATS_ENABLE_HELP},
	{6,7,menu_enableallcodes,MENU_ICONS_CHEATS_ENABLEALL,MENU_ICONS_CHEATS_ENABLEALL_HELP},
	{6,8,menu_removecode,MENU_ICONS_CHEATS_REMOVE,MENU_ICONS_CHEATS_REMOVE_HELP},
	{6,9,menu_removeallcodes,MENU_ICONS_CHEATS_REMOVEALL,MENU_ICONS_CHEATS_REMOVEALL_HELP},
	// ABOUT
	{7,0,menu_credits,MENU_ICONS_ABOUT_CREDITS,0},
	{7,1,menu_versioninfos,MENU_ICONS_ABOUT_VERSION,0},
};


int root_menu(void) {
	int retval;
	int selected=0;
	int i;
	const char *cheats_prevmsg_str = s9xTYL_msg[MENU_CHEATS_PREVPAGE];
	int cheats_prevmsg_len = strlen(cheats_prevmsg_str);

	//pgFillAllvram(0);
	//wait for no input
	while (get_pad()) pgWaitV();


	/* Route all menu/submenu/dialog CPU drawing through RAM + GU DMA blit
	 * so PPSSPP immediately invalidates Zelda's cached GPU gameplay framebuffer. */
	pgSetMenuFbMode(1);

	menu_bg=(u16*)malloc(480*272*2);
	if (!menu_bg) {
		pgSetMenuFbMode(0);
		msgBoxLines(s9xTYL_msg[ERR_OUT_OF_MEM], 60);
		return -1;
	}
	menu_buildbg();

	fx_init();
	menu_basic(0);
	pgScreenFlipV2();

	if (os9x_menumusic) menu_startmusic();

	menu_scrolling=0;
	retval=0;
	pad_cnt=old_pad=new_pad=pad_cnt_acc=0;
	cheats_modified=0;
	menu_modified=0;

	for (;;) {
		menu_basic(selected);
		if (!g_bLoop) {retval=1;break;}

		if (!menu_scrolling) {

			if (Cheat.num_cheats && menu_current_xmb_index == MENU_XMB_CHEATS) {
				//cheats menu, scrolling off => drawcode list
				int cheats_cur = cheats_first;
				cheats_nextpage_available = Cheat.num_cheats - cheats_first > 15;
				int cheats_dispnum = cheats_nextpage_available ? 15 : Cheat.num_cheats - cheats_first;

				menu_alertmsg(s9xTYL_msg[MENU_STATUS_GENERIC_NEEDRELOAD]);


				pgFillBox(280, 15, 479, 28 + cheats_dispnum * 10 + 3, COLOR_PIXEL_GROUND2); pgDrawFrame(280, 15, 479, 28 + cheats_dispnum * 10 + 3, COLOR_PIXEL_BORDER);

				mh_print(290, 18, cheats_prevmsg_str, cheats_first ? CHEATS_ACTIVE_COL : CHEATS_DISABLED_COL);
				mh_print(290 + cheats_prevmsg_len * 5, 18, " " SJIS_STAR, CHEATS_ACTIVE_COL);
				mh_print(290 + (cheats_prevmsg_len + 4) * 5, 18, s9xTYL_msg[MENU_CHEATS_NEXTPAGE],
					cheats_nextpage_available ? CHEATS_ACTIVE_COL : CHEATS_DISABLED_COL);
				for (i = 0; i < cheats_dispnum; i++) {
					sprintf(str_tmp,"%s:%06X -> %02X",
						Cheat.c[cheats_cur].name,
						Cheat.c[cheats_cur].address,
						Cheat.c[cheats_cur].byte);
					mh_print(290, 28+i*10, str_tmp, Cheat.c[cheats_cur].enabled ? CHEATS_ACTIVE_COL : CHEATS_DISABLED_COL);
					cheats_cur++;
				}
			}


			if (!selected) {
				//main menu

#ifdef HOME_HOOK
        if( readHomeButton() > 0 )
        {
		if (inputBox(s9xTYL_msg[ASK_EXIT])) {
			StopSoundThread();
			S9xExit();
		}
        }
#endif
				//process input
				if (new_pad & PSP_CTRL_SELECT) {
					if (os9x_menumusic) {
						menu_stopmusic();
						menu_startmusic();
					}
				} else if (new_pad & os9x_btn_negative_code){
					os9x_beep1();
					retval=0;break;
				} else if (new_pad & os9x_btn_positive_code){
					os9x_beep1();
					selected=1;
					//wait for button release
					while (get_pad()) pgWaitV();
				} else if (new_pad & PSP_CTRL_RIGHT){
					menu_current_xmb_index++;
					if (menu_current_xmb_index>=MENU_XMB_ICONS_NB) menu_current_xmb_index=0;
					os9x_beep1();
					if (!(new_pad & PSP_CTRL_LTRIGGER)) menu_scrolling=64;
					menu_cnt2=0;
				} else if (new_pad & PSP_CTRL_LEFT){
					menu_current_xmb_index--;
					if (menu_current_xmb_index<0) menu_current_xmb_index=MENU_XMB_ICONS_NB-1;
					os9x_beep1();
					if (!(new_pad & PSP_CTRL_LTRIGGER)) menu_scrolling=-64;
					menu_cnt2=0;
				} else	if (new_pad & PSP_CTRL_RTRIGGER){
					/*menu_current_xmb_index++;
					if (menu_current_xmb_index>=MENU_XMB_ICONS_NB) menu_current_xmb_index=0;
					os9x_beep1();
					menu_cnt2=0;*/
					if (menu_current_xmb_index == MENU_XMB_CHEATS)
						if (cheats_nextpage_available) cheats_first += 15;
#ifndef FW3X
					else {
						os9x_usballowed=!os9x_usballowed;
        					if (os9x_usballowed) {
        						msgBoxLines(s9xTYL_msg[INFO_USB_ON], 30);
        						initUSBdrivers();
        					} else {
        						msgBoxLines(s9xTYL_msg[INFO_USB_OFF], 30);
        						endUSBdrivers();
        					}
					}
#endif
				} else if (new_pad & PSP_CTRL_LTRIGGER){
					if (menu_current_xmb_index == MENU_XMB_CHEATS)
						if (cheats_first) cheats_first -= 15;
					/*menu_current_xmb_index--;
					if (menu_current_xmb_index<0) menu_current_xmb_index=MENU_XMB_ICONS_NB-1;
					os9x_beep1();
					menu_cnt2=0;*/
				} else if (new_pad & PSP_CTRL_UP){
					menu_current_xmb_index_entry[menu_current_xmb_index]--;
					if (menu_current_xmb_index_entry[menu_current_xmb_index]<0) {
						if (pad_cnt>1) {
							menu_current_xmb_index_entry[menu_current_xmb_index]=menu_xmb_icons[menu_current_xmb_index].menu_entries_nb-1;
							os9x_beep1();
						}
						else menu_current_xmb_index_entry[menu_current_xmb_index]=0;
					} else os9x_beep1();
					/*if (menu_current_xmb_index_entry[menu_current_xmb_index]>0) {
          	menu_current_xmb_index_entry[menu_current_xmb_index]--;
            os9x_beep1();
       		} else {
            if (menu_current_xmb_index>0) {
            	menu_current_xmb_index--;
            } else {
            	menu_current_xmb_index = MENU_XMB_ICONS_NB-1;
            }
            // Warning : index changed from here.
            menu_current_xmb_index_entry[menu_current_xmb_index] = menu_xmb_icons[menu_current_xmb_index].menu_entries_nb-1;
            os9x_beep1();
            menu_scrolling=-64;
            menu_cnt2=0;
       		}*/
				} else if (new_pad & PSP_CTRL_DOWN){
					menu_current_xmb_index_entry[menu_current_xmb_index]++;
					if (menu_current_xmb_index_entry[menu_current_xmb_index]>=menu_xmb_icons[menu_current_xmb_index].menu_entries_nb) {
						if (pad_cnt>1) {
							os9x_beep1();
							menu_current_xmb_index_entry[menu_current_xmb_index]=0;
						} else menu_current_xmb_index_entry[menu_current_xmb_index]=menu_xmb_icons[menu_current_xmb_index].menu_entries_nb-1;
					} else os9x_beep1();
					/*if (menu_current_xmb_index_entry[menu_current_xmb_index]<menu_xmb_icons[menu_current_xmb_index].menu_entries_nb-1) {
						menu_current_xmb_index_entry[menu_current_xmb_index]++;
            os9x_beep1();
       		} else {
						// SAME CODE AS RIGHT BUT... Set last item as selected.
            if (menu_current_xmb_index<MENU_XMB_ICONS_NB-1) {
            	menu_current_xmb_index++;
            } else {
            	menu_current_xmb_index = 0;
            }
            // Warning : index changed from here.
            menu_current_xmb_index_entry[menu_current_xmb_index] = 0;
            os9x_beep1();
            menu_scrolling=64;
            menu_cnt2=0;
       		}*/
				} SNAPSHOT_CODE()
			} else {
				//swap screen : show submenu
				uint16 *src,*dst;
				src=(u16 *)pgGetVramAddr(0,0);
				//add the 'X to return' message at bottom
				sprintf(str_tmp, s9xTYL_msg[MENU_STATUS_GENERIC_MSG1], os9x_btn_negative_str);
				mh_printCenter(260, str_tmp, INFOBAR_COL);
				pgScreenFlipV2();
				//and initiate new screen
				dst=(u16 *)pgGetVramAddr(0,0);
				if (dst != src) {
					memcpy(dst,src,LINESIZE*272*2);
				}
				//add the 'X to return' message at bottom
				sprintf(str_tmp, s9xTYL_msg[MENU_STATUS_GENERIC_MSG1], os9x_btn_negative_str);
				mh_printCenter(260, str_tmp, INFOBAR_COL);


				//call the sub-function
				int i;
				for (i=0;i<MENU_XMB_ENTRIES_NB;i++) {
					if (menu_xmb_entries[i].menu_family_id==menu_current_xmb_index) {
						if (menu_xmb_entries[i].menu_id==menu_current_xmb_index_entry[menu_current_xmb_index]) break;
					}
				}
				if (i < MENU_XMB_ENTRIES_NB) {
					retval=menu_xmb_entries[i].menu_func(0);
					if (os9x_menumusic&&(!menu_music)) menu_startmusic();
					if ((!os9x_menumusic)&&menu_music) menu_stopmusic();
				}
				//wait for release
				while (get_pad()) pgWaitV();
				selected=0;
				if (retval) break;
			}
		}

		//swap screen
		pgScreenFlipV2();
	}

	//wait for no input
	while (get_pad()) pgWaitV();

	fx_close();
	free(menu_bg);

	menu_stopmusic();

	if (cheats_modified) {
		os9x_savecheats();
	}


	pgSetMenuFbMode(0);
	pgFillAllvram(COLOR_PIXEL_GROUND);
	pgScreenFlipV2();

	//exit
	return retval;
}
