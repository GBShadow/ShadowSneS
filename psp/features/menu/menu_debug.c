/*
 * menu_debug.c - Debug/hacks menu slice (Phase 4A, T19).
 */
#include "menu_debug.h"
#include "menu_internal.h"
#include "help_data.h"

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

int os9x_ignore_fixcol,os9x_ignore_winclip,os9x_ignore_addsub,os9x_ignore_palwrite,
	os9x_gfx_fastmode7,os9x_fix_hires,os9x_apufix,os9x_old_accel;
extern int os9x_SA1_exec;
#define DEBUGMENU_ITEMS 20

menu_time_t os9xpsp_debugmenu[DEBUGMENU_ITEMS]={
	{"Passadas de render : ", HELP_SHOWPASS, NULL, &os9x_showpass, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"--------",-1,NULL,NULL,0,{0},0,{NULL}},
	{"Speed hacks : ", HELP_APPLYHACKS, NULL, &os9x_applyhacks, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"--------",-1,NULL,NULL,0,{0},0,{NULL}},
	{"Ignorar cor fixa : ", HELP_IGNORE_FIXCOL, NULL, &os9x_ignore_fixcol, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"Ignorar recorte janela : ", HELP_IGNORE_WINCLIP, NULL, &os9x_ignore_winclip, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"Ignorar modos Add/Sub : ", HELP_IGNORE_ADDSUB, NULL, &os9x_ignore_addsub, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"Ignorar escrita paleta : ", HELP_IGNORE_PALWRITE, NULL, &os9x_ignore_palwrite, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"Paleta simples : ",-1,NULL,&os9x_fix_hires,2,{0,1},0,{"Desl.","Lig."}},
	{"Acel. PSP antiga : ", -1, NULL, &os9x_old_accel, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"--------",-1,NULL,NULL,0,{0},0,{NULL}},
	{"Sem transparencia : ", HELP_EASY, NULL, &os9x_easy, 2, {0, 1}, 0,{"Desl.", "Lig."}},
	{"Sprites rapidos : ", HELP_FASTSPRITE, NULL, &os9x_fastsprite, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"--------",-1,NULL,NULL,0,{0},0,{NULL}},
	{"OBJ : ", HELP_OBJ, NULL, &os9x_OBJ, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"BG0 : ", HELP_BG0, NULL, &os9x_BG0, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"BG1 : ", HELP_BG1, NULL, &os9x_BG1, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"BG2 : ", HELP_BG2, NULL, &os9x_BG2, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"BG3 : ", HELP_BG3, NULL, &os9x_BG3, 2, {0, 1}, 0, {"Desl.", "Lig."}},
	{"Opcao SA1 : ",-1,NULL,&os9x_SA1_exec,9,{1,2,3,4,5,6,7,8,9},1,{"1","2","3","4","5","6","7","8","9"}}
};


int show_debugmenu(char *mode) {
	//int counter=0;
	unsigned long color=RGB_WHITE;
	static const char **help_data;
	static int sel=0;
	int rows=28,x, y, h, i,j,top=0;
	int cpt;
	int retval;

	if (mode) {mode[0]=0; return 0;}

	while (get_pad()) pgWaitV();

	os9x_ignore_fixcol=(os9x_hack&PPU_IGNORE_FIXEDCOLCHANGES?1:0);
	os9x_ignore_winclip=(os9x_hack&PPU_IGNORE_WINDOW?1:0);
	os9x_ignore_addsub=(os9x_hack&PPU_IGNORE_ADDSUB?1:0);
	os9x_ignore_palwrite=(os9x_hack&PPU_IGNORE_PALWRITE?1:0);
	os9x_gfx_fastmode7=(os9x_hack&GFX_FASTMODE7?1:0);
	os9x_apufix=(os9x_hack&APU_FIX?1:0);
	os9x_fix_hires=(os9x_hack&HIRES_FIX?1:0);
	os9x_old_accel=(os9x_hack&OLD_PSP_ACCEL?1:0);

	//init menu indexes

	for (j=0;j<DEBUGMENU_ITEMS;j++) {
		if (os9xpsp_debugmenu[j].value_int) {			//menu entry has a variable
			int cur=*(os9xpsp_debugmenu[j].value_int);    //current value
			for (i=0;i<os9xpsp_debugmenu[j].values_list_size;i++){ //browse list to find index
    		if (cur==os9xpsp_debugmenu[j].values_list[i]) {
    			os9xpsp_debugmenu[j].value_index=i;
    			break;
    		}
      }
    }
	}

	switch (os9x_language) {
		case PSP_SYSTEMPARAM_LANGUAGE_JAPANESE:
			i = HELP_JA;
			break;
		case PSP_SYSTEMPARAM_LANGUAGE_CHINESE_SIMPLIFIED:
			i = HELP_CH;
			break;
		case PSP_SYSTEMPARAM_LANGUAGE_CHINESE_TRADITIONAL:
			i = HELP_CH;
			break;
		default:
			i = HELP_EN;
			break;
	}
	help_data = help_data_ml[i];

	old_pad=0;
	cpt=0;
	for(;;){
		show_bg(menu_bg);
    show_batteryinfo();
    show_usbinfo();

		new_pad=0;
    if (!pad_cnt) new_pad=get_pad();
    else pad_cnt--;
    pgWaitV();
		if (new_pad) {
			if (old_pad==new_pad) pad_cnt=1/*2*/;
			else pad_cnt=5;
		 	old_pad=new_pad;
		}

		if(new_pad & os9x_btn_positive_code){
			if (os9xpsp_debugmenu[sel].menu_func)
				if ((*os9xpsp_debugmenu[sel].menu_func)(0)) {retval=0;break;}
		} else if(new_pad & PSP_CTRL_TRIANGLE)   {
			if (os9xpsp_debugmenu[sel].help_index>=0)
				inputBoxOK(help_data[os9xpsp_debugmenu[sel].help_index]);
		} else if(new_pad & os9x_btn_negative_code)   { retval= 0;break; }
    else if(new_pad & PSP_CTRL_UP)      { sel--;os9x_beep1();    }
    else if(new_pad & PSP_CTRL_DOWN)    { sel++;os9x_beep1();    }
    else if(new_pad & PSP_CTRL_LTRIGGER)      { sel-=10;if (sel<0) sel=0;os9x_beep1();    }
    else if(new_pad & PSP_CTRL_RTRIGGER)    { sel+=10;if (sel>=DEBUGMENU_ITEMS) sel=DEBUGMENU_ITEMS-1;os9x_beep1();    }
    else if(new_pad & PSP_CTRL_LEFT)    {
    	if (os9xpsp_debugmenu[sel].value_int){
    		MENU_CHGVAL();
    		if (os9xpsp_debugmenu[sel].value_index>0) os9xpsp_debugmenu[sel].value_index--;
    		*(os9xpsp_debugmenu[sel].value_int)=os9xpsp_debugmenu[sel].values_list[os9xpsp_debugmenu[sel].value_index];
    	}
    }
    else if(new_pad & PSP_CTRL_RIGHT)    {
    	if (os9xpsp_debugmenu[sel].value_int){
    		MENU_CHGVAL();
    		if (os9xpsp_debugmenu[sel].value_index<os9xpsp_debugmenu[sel].values_list_size-1) os9xpsp_debugmenu[sel].value_index++;
    		*(os9xpsp_debugmenu[sel].value_int)=os9xpsp_debugmenu[sel].values_list[os9xpsp_debugmenu[sel].value_index];
    	}
    } SNAPSHOT_CODE()



		if(top > DEBUGMENU_ITEMS-rows)	top=DEBUGMENU_ITEMS-rows;
		if(top < 0)				top=0;
		if(sel >= DEBUGMENU_ITEMS)		sel=0;
		if(sel < 0)				sel=DEBUGMENU_ITEMS-1;
		if(sel >= top+rows)		top=sel-rows+1;
		if(sel < top)			top=sel;


    //pgPrint(1,0,TITLE_COL,"[" EMUNAME_VERSION "] - Menu");
    //pgPrint(1,33,INFOBAR_COL,"\1 OK \2 Main menu \5,\7 to select ,\6,\b to change value");
    //pgPrint(1,0,TITLE_COL,"[" EMUNAME_VERSION "] - Menu");
    mh_print(0, 0, s9xTYL_msg[MENU_TITLE_MISC_HACKDEBUG], TITLE_COL);
    //pgPrint(1,33,INFOBAR_COL,"\1 OK \2 Return game \5,\7 to select ,\6,\b to change value");
    {
    	char status_bar[100];
    	if (os9xpsp_debugmenu[sel].menu_func)
		sprintf(status_bar, s9xTYL_msg[MENU_STATUS_MISC_HACKDEBUG_FUNC], os9x_btn_positive_str, os9x_btn_negative_str);
    	else sprintf(status_bar, s9xTYL_msg[MENU_STATUS_MISC_HACKDEBUG], os9x_btn_negative_str);
    	if (os9xpsp_debugmenu[sel].help_index>=0) {
    		switch ((cpt>>3)&7) {
			case 0:
    			case 7:
    				strcat(status_bar, s9xTYL_msg[MENU_STATUS_MISC_HACKDEBUG_HELP_0]);
				break;
			case 1:
    			case 6:
    				strcat(status_bar, s9xTYL_msg[MENU_STATUS_MISC_HACKDEBUG_HELP_1]);
				break;
    			case 2:
			case 5:
    				strcat(status_bar, s9xTYL_msg[MENU_STATUS_MISC_HACKDEBUG_HELP_2]);
				break;
    			case 3:
			case 4:
    				strcat(status_bar, s9xTYL_msg[MENU_STATUS_MISC_HACKDEBUG_HELP_3]);
				break;
    		}
    	}
    	else strcat(status_bar, s9xTYL_msg[MENU_STATUS_MISC_HACKDEBUG_0]);
    	mh_print(8,260,  status_bar,INFOBAR_COL);
		}

		if(DEBUGMENU_ITEMS > rows){
			h = 219;
			pgDrawFrame(445,25,446,243,(0xd<<0)|(0xd<<5)|(0x17<<10));
			pgFillBox(448, h*top/DEBUGMENU_ITEMS + 25,460, h*(top+rows)/DEBUGMENU_ITEMS + 25,
				(0xd<<0)|(0xd<<5)|(0x17<<10));
			pgFillBox(448+1, h*top/DEBUGMENU_ITEMS + 25+1,460-1, h*(top+rows)/DEBUGMENU_ITEMS + 25 -1,
				(0x17<<0)|(0x17<<5)|(0x1f<<10));
		}

		x=4; y=3;
		for(i=0; i<rows; i++){
			if(top+i >= DEBUGMENU_ITEMS) break;
			if(top+i == sel) color = SEL_COL;
			else			 color = FILE_COL;

			if (color==SEL_COL) {

				if (os9xpsp_debugmenu[top+i].value_int) {
					pgPrintSel(x, y, ((30)|(30<<5)|(31<<10)), os9xpsp_debugmenu[top+i].label);
					if (os9xpsp_debugmenu[top+i].values_list_label[0]) {
						int ind=os9xpsp_debugmenu[top+i].value_index;
						pgPrint(x+strlen(os9xpsp_debugmenu[top+i].label), y, ((31)|(29<<5)|(30<<10)), os9xpsp_debugmenu[top+i].values_list_label[ind]);
					}	else pgPrintDec(x+strlen(os9xpsp_debugmenu[top+i].label), y, ((31)|(29<<5)|(30<<10)), *(os9xpsp_debugmenu[top+i].value_int));
				} else if (os9xpsp_debugmenu[top+i].menu_func) pgPrintSel(x, y, ((28)|(31<<5)|(28<<10)), os9xpsp_debugmenu[top+i].label);
				else pgPrintSel(x, y, ((24)|(24<<5)|(24<<10)), os9xpsp_debugmenu[top+i].label);

			}
			else {
				if (os9xpsp_debugmenu[top+i].value_int) {
					pgPrint(x, y, ((20)|(20<<5)|(31<<10)), os9xpsp_debugmenu[top+i].label);
					if (os9xpsp_debugmenu[top+i].values_list_label[0]) {
						int ind=os9xpsp_debugmenu[top+i].value_index;
						pgPrint(x+strlen(os9xpsp_debugmenu[top+i].label), y, COLOR_PIXEL_ACCENT, os9xpsp_debugmenu[top+i].values_list_label[ind]);
					}	else pgPrintDec(x+strlen(os9xpsp_debugmenu[top+i].label), y, COLOR_PIXEL_ACCENT, *(os9xpsp_debugmenu[top+i].value_int));
				} else if (os9xpsp_debugmenu[top+i].menu_func) pgPrint(x, y, ((16)|(24<<5)|(16<<10)), os9xpsp_debugmenu[top+i].label);
				else pgPrint(x, y, ((20)|(20<<5)|(20<<10)), os9xpsp_debugmenu[top+i].label);
			}
			y+=1;
		}

		pgScreenFlipV2();
		cpt++;
	}

	while (get_pad()) pgWaitV();

	os9x_hack=0;
	os9x_hack|=(os9x_ignore_fixcol?PPU_IGNORE_FIXEDCOLCHANGES:0);
	os9x_hack|=(os9x_ignore_winclip?PPU_IGNORE_WINDOW:0);
	os9x_hack|=(os9x_ignore_addsub?PPU_IGNORE_ADDSUB:0);
	os9x_hack|=(os9x_ignore_palwrite?PPU_IGNORE_PALWRITE:0);
	os9x_hack|=(os9x_gfx_fastmode7?GFX_FASTMODE7:0);
	os9x_hack|=(os9x_apufix?APU_FIX:0);
	os9x_hack|=(os9x_fix_hires?HIRES_FIX:0);
	os9x_hack|=(os9x_old_accel?OLD_PSP_ACCEL:0);
	return retval;
}

