/*
 * menu_about.c - Credits/version info slice (Phase 4A, T18).
 */
#include "menu_about.h"
#include "menu_internal.h"
#include "menu_music.h"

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
#include <math.h>
#include <string.h>
#endif

int menu_credits(char *mode) {
	int retval=0;
	int to_exit=0;
	int oldmenu_music;
	if (mode) {mode[0]=0;return 0;}

	menu_panel_pos=479;
	menu_cnt2=0;

	oldmenu_music=menu_music;
	if (!menu_music) menu_startmusic();
	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		mh_printLimit(menu_panel_pos+5,15,479,272,"Base : YoyoFR & Laxer3a",CODE_COL);
		mh_printLimit(menu_panel_pos+5,25,479,272,"Mod : 173210, Ruka & 33(76)",CODE_COL);
		if (menu_panel_pos+5+40<479-40) pgDrawFrame(menu_panel_pos+5+40,40,479-40,40,CODE2_COL);
		if (menu_panel_pos+5+40<479-40) pgDrawFrame(menu_panel_pos+5+40,41,479-40,41,CODE3_COL);

		mh_printLimit(menu_panel_pos+5,50,479,272,"UI/Artes : ShadowSneS",GFX_COL);
		mh_printLimit(menu_panel_pos+5,60,479,272,"Identidade Indigo Pixel",GFX_COL);
		mh_printLimit(menu_panel_pos+5,70,479,272,"Fundos originais : Pochi",GFX_COL);
		mh_printLimit(menu_panel_pos+5,80,479,272,"(diversos artistas)",GFX_COL);
		mh_printLimit(menu_panel_pos+5,90,479,272,"Icones XMB : ShadowSneS",GFX_COL);
		mh_printLimit(menu_panel_pos+5,100,479,272,"        (pixel art 16x16)",GFX_COL);
		if (menu_panel_pos+5+40<479-40) pgDrawFrame(menu_panel_pos+5+40,115,479-40,115,GFX2_COL);
		if (menu_panel_pos+5+40<479-40) pgDrawFrame(menu_panel_pos+5+40,116,479-40,116,GFX3_COL);

		mh_printLimit(menu_panel_pos+5,123,479,272,"Agradecimentos (sem ordem) : ",GREETINGS0_COL);
		mh_printLimit(menu_panel_pos+5,135,479,272,"autores do snes9x",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,145,479,272,"bifuteki (primeiro port)",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,155,479,272,"zelurker",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,165,479,272,"tinnus",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,175,479,272,"thunderz",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,185,479,272,"smith",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,195,479,272,"Y",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,205,479,272,"radius",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,215,479,272,"Chris Swindle",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,225,479,272,"Danzel",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,235,479,272,"comunidade ps2dev e psp",GREETINGS_COL);
		mh_printLimit(menu_panel_pos+5,245,479,272,"doadores e apoiadores ^=^",GREETINGS_COL);



    if (to_exit) {
    	if (menu_panel_pos>=479) break;
    } else {
    	if (new_pad&(os9x_btn_negative_code|PSP_CTRL_LEFT)) {
    		os9x_beep1();
    		to_exit=1;
    		menu_cnt2=0;
    	}

    	if (new_pad & PSP_CTRL_SELECT) {
					menu_stopmusic();
					menu_startmusic();
			} SNAPSHOT_CODE()
    }
    //swap screen
		pgScreenFlipV2();
	}

	if (!oldmenu_music) menu_stopmusic();
	return retval;
}

int menu_versioninfos(char *mode) {
	int to_exit=0;
	int retval=0;

	if (mode) {mode[0]=0;return 0;}

	menu_panel_pos=479;
	menu_cnt2=0;

	for (;;) {
		menu_basic(2+to_exit);
		if (!g_bLoop) {retval=1;break;}

		mh_printLimit(menu_panel_pos+5,104,479,272,EMUNAME_VERSION,CODE_COL);
		sprintf(str_tmp, s9xTYL_msg[MENU_ABOUT_VERSION_TIMESTAMP], __DATE__);
		mh_printLimit(menu_panel_pos+5,104+15,479,272,str_tmp,GFX_COL);
		sprintf(str_tmp, s9xTYL_msg[MENU_ABOUT_VERSION_GCCVER], __VERSION__);
		mh_printLimit(menu_panel_pos+5,104+30,479,272,str_tmp,GREETINGS0_COL);
		sprintf(str_tmp,"CRC32 : 0x%X",g_ROMCRC32);
		mh_printLimit(menu_panel_pos+5,104+45,479,272,str_tmp,GREETINGS0_COL);

		if (to_exit) {
			if (menu_panel_pos>=479) return 0;
		} else {
			if (new_pad&(os9x_btn_negative_code|PSP_CTRL_LEFT)) {
				os9x_beep1();
				to_exit=1;
				menu_cnt2=0;
			} SNAPSHOT_CODE()
		}
		//swap screen
		pgScreenFlipV2();
	}

	return retval;
}

