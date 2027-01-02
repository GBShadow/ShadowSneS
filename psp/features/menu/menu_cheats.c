/*
 * menu_cheats.c - Cheat code menu slice (Phase 4A, T20).
 */
#include "menu_cheats.h"
#include "menu_internal.h"
#ifdef HOST_TEST_BUILD
#include <stddef.h>
#include "cptbl.h"
#else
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
#include "psputility_osk.h"
#include "danzeff.h"
#include "cptbl.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#endif
void menu_osk_decode_to_sjis_clamped(const unsigned short *outtext, char *name, size_t max_chars) {
	size_t i, j = 0;
	int k;
	if (!name) return;
	if (!outtext || max_chars == 0) {
		name[0] = 0;
		return;
	}
	for (i = 0; outtext[i] && j < max_chars; i++) {
		for (k = 0; k < TOTAL_TBL; k++) {
			if (outtext[i] == map[k][1]) {
				int code = map[k][0];
				if (code > 0xFF) {
					if (j + 2 > max_chars) {
						name[j] = 0;
						return;
					}
					name[j++] = (char)(code >> 8);
					name[j++] = (char)(code & 0xFF);
				} else {
					name[j++] = (char)(code & 0xFF);
				}
				break;
			}
		}
		if (k == TOTAL_TBL) {
			name[j++] = '?';
		}
	}
	name[j] = 0;
}
#ifndef HOST_TEST_BUILD
void menu_inputName(char *name) {
	SceCtrlData paddata;
	//int oldmenufx;
	int exit_osk;
	unsigned char key,name_pos;
	const unsigned char max_name_len = 21; // Cheat.c[i].name has 22 bytes incl. NUL
	//oldmenufx=os9x_menufx;
	//os9x_menufx=1;
//	danzeff_load16(LaunchDir);
	if (os9x_osk)
	{
		if (!danzeff_isinitialized()) {
			msgBoxLines(s9xTYL_msg[ERR_INIT_OSK], 20);
		} else {
			danzeff_moveTo(20,20);
			exit_osk=0;
			name_pos=0;
			while (name_pos < max_name_len && name[name_pos]) name_pos++;
			while (!exit_osk) {
				menu_basic(-1);
				sceCtrlPeekBufferPositive(&paddata, 1);
				switch (key=danzeff_readInput(paddata)) {
					case DANZEFF_START:exit_osk=1;break;
					case DANZEFF_SELECT:exit_osk=2;break;
					case 8://backspace
						if (name_pos>0) {
							name_pos--;
						}
						name[name_pos]=0;
						break;
					default:
						if (key>=32 && name_pos < max_name_len) {
							name[name_pos++]=key;
							name[name_pos]=0;
						}
						break;
				}
				mh_printSel_light(200,20,name,0xFFFF,menu_current_smoothing);
				danzeff_render();
				pgScreenFlipV2();
			}
		}
	} else {
		int done = 0,i,j,k;
		// INIT OSK
		unsigned short intext[128]  = { 0 }; // text already in the edit box on start
		unsigned short outtext[128] = { 0 }; // text after input
		unsigned short desc[128]; // description
		SceUtilityOskData data[1];
		SceUtilityOskParams osk;
		unsigned const char *src = (unsigned const char *)s9xTYL_msg[MENU_CHEATS_ENTERNAME];
		for (i = 0; *src && i < 127; i++) {
			if ((0x80 < *src && *src < 0xA0) || (0xDF < *src && *src < 0xF0)) {
				k = *src++;
				if (!*src) break;
				k += *src++ << 8;
			}
			else k = *src++;
			for (j = 0; j < TOTAL_TBL; j++)
				if (map[j][0] == k)
					break;
			if (j == TOTAL_TBL) {
				desc[i] = '?';
				continue;
			}
			desc[i] = map[j][1];
		}
		desc[i] = 0;
		memset(&data, 0, sizeof(data));
		data[0].language = os9x_language; // english
		data[0].lines = 1; // just online
		data[0].unk_24 = 1; // set to 1
		data[0].desc = desc;
		data[0].intext = intext;
		data[0].outtextlength = 128; // sizeof(outtext) / sizeof(unsigned short)
		data[0].outtextlimit = max_name_len; // just allow n chars
		data[0].outtext = outtext;
		memset(intext,0,128*2);
		for(i = 0; i < max_name_len && name[i]; i++) {
			intext[i]=(unsigned char)name[i];
		}
		memset(&osk, 0, sizeof(osk));
		osk.base.size = sizeof(osk);
		sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &osk.base.language);
		sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_UNKNOWN, &osk.base.buttonSwap);
		osk.base.graphicsThread = 17;
		osk.base.accessThread = 19;
		osk.base.fontThread = 18;
		osk.base.soundThread = 16;
		osk.datacount = 1;
		osk.data = data;
		int rc = sceUtilityOskInitStart(&osk);
		if(rc) return;
		while(!done) {
			menu_basic(-2);
			if (!os9x_menufx) {
				sceGuStart(GU_DIRECT,list);
				//set draw buffer
				sceGuDrawBuffer(GU_PSM_5551,(void*)pgGetVramAddr(0,0),512);
				sceGuFinish();
				sceGuSync(0,0);
			}
			switch(sceUtilityOskGetStatus()) {
				case PSP_UTILITY_DIALOG_INIT :
					j = mh_length(s9xTYL_msg[INIT_OSK]);
					i=(480-j)/2;
					pgDrawFrame(i-5-1,125-1,i+j+5+1,145+1,12|(2<<5)|(2<<10));
  					pgDrawFrame(i-5-2,125-2,i+j+5+2,145+2,28|(10<<5)|(10<<10));
					pgFillBox(i-5,125,i+j+5,145,(20)|(4<<5)|(4<<10));
					mh_print(i, 130, s9xTYL_msg[INIT_OSK], 31 | (28 << 5) | (24 << 10));
					break;
				case PSP_UTILITY_DIALOG_VISIBLE :
					sceUtilityOskUpdate(2); // 2 is taken from ps2dev.org recommendation
					break;
				case PSP_UTILITY_DIALOG_QUIT :
					sceUtilityOskShutdownStart();
					break;
				case PSP_UTILITY_DIALOG_FINISHED :
					done = 1;
					break;
				case PSP_UTILITY_DIALOG_NONE :
				default :
					break;
			}
			pgScreenFlipV2();
		}
		if (data[0].result!=PSP_UTILITY_OSK_RESULT_CHANGED) return;
		menu_osk_decode_to_sjis_clamped(data[0].outtext, name, max_name_len);
	}
	//os9x_menufx=oldmenufx;
//	danzeff_free();
}
int menu_addRAWcode(char *mode) {
	int retval=0;
	char my_code[16];
	uint32 data = 0;
	if (mode) {mode[0]=0;return 0;}
	//wait for no input
	while (get_pad()) pgWaitV();
	sprintf(my_code,"00000000");
	retval = InputCodeBox(s9xTYL_msg[MENU_CHEATS_ENTERRAW], "%X%X%X%X%X%X - %X%X", my_code);
	if (!retval) {
		sscanf (my_code, "%x", &data);
		uint32 address = data >> 8;
    uint8 byte = (uint8) data;
		cheats_modified=1;
		if (S9xAddCheat(1,1,address,byte)) {
			msgBoxLines(s9xTYL_msg[ERR_ADD_CODE], 60);
		} else {
			sprintf(Cheat.c[Cheat.num_cheats-1].name,"cht%d",Cheat.num_cheats);
			menu_inputName(Cheat.c[Cheat.num_cheats-1].name);
			S9xEnableCheat(Cheat.num_cheats-1);
		}
	}
	retval=0;
	return retval;
}
int menu_addGGcode(char *mode) {
	int retval=0;
	char my_code[16],ggcode[16];
	uint8 byte;
	uint32 address;
	if (mode) {mode[0]=0;return 0;}
	//wait for no input
	while (get_pad()) pgWaitV();
	sprintf(my_code,"00000000");
	retval = InputCodeBox(s9xTYL_msg[MENU_CHEATS_ENTERGG], "%X%X%X%X-%X%X%X%X", my_code);
	if (!retval) {
		memcpy(ggcode,my_code,4);
		memcpy(ggcode+5,my_code+4,5);
		ggcode[4]='-';
		const char *res_str=S9xGameGenieToRaw(ggcode,&address,&byte);
		if (res_str) msgBoxLines(res_str,60);
		else {
			//add code to list
			cheats_modified=1;
			if (S9xAddCheat(1,1,address,byte)) {
				msgBoxLines(s9xTYL_msg[ERR_ADD_CODE], 60);
			} else {
				sprintf(Cheat.c[Cheat.num_cheats-1].name,"cht%d",Cheat.num_cheats);
				menu_inputName(Cheat.c[Cheat.num_cheats-1].name);
				S9xEnableCheat(Cheat.num_cheats-1);
			}
		}
	}
	retval=0;
	return retval;
}
int menu_addPARcode(char *mode) {
	int retval=0;
	char my_code[16];
	uint32 address;
	uint8 byte;
	if (mode) {mode[0]=0;return 0;}
	//wait for no input
	while (get_pad()) pgWaitV();
	sprintf(my_code,"00000000");
	retval = InputCodeBox(s9xTYL_msg[MENU_CHEATS_ENTERPAR], "%X%X%X%X%X%X%X%X", my_code);
	if (!retval) {
		const char *res_str=S9xProActionReplayToRaw(my_code,&address,&byte);
		if (res_str) msgBoxLines(res_str,60);
		else {
			//add code to list
			cheats_modified=1;
			if (S9xAddCheat(1,1,address,byte)) {
				msgBoxLines(s9xTYL_msg[ERR_ADD_CODE], 60);
			} else {
				sprintf(Cheat.c[Cheat.num_cheats-1].name,"cht%d",Cheat.num_cheats);
				menu_inputName(Cheat.c[Cheat.num_cheats-1].name);
				S9xEnableCheat(Cheat.num_cheats-1);
			}
		}
	}
	retval=0;
	return retval;
}
int menu_addGFcode(char *mode) {
	int retval=0;
	char my_code[16];
	uint32 address;
	uint8 num_bytes,sram,bytes[3],c;
	if (mode) {mode[0]=0;return 0;}
	//wait for no input
	while (get_pad()) pgWaitV();
	sprintf(my_code,"00000000000000");
	retval = InputCodeBox(s9xTYL_msg[MENU_CHEATS_ENTERGF], "%X%X%X%X%X%X%X%X%X%X%X%X%X%X", my_code);
	if (!retval) {
		const char *res_str=S9xGoldFingerToRaw(my_code,&address,&sram,&num_bytes,bytes);
		if (res_str) msgBoxLines(res_str,60);
		else {
			//add code to list
			cheats_modified=1;
			for (c = 0; c < num_bytes; c++) {
			  if (S9xAddCheat (1, 1, address + c, bytes [c])) {
				msgBoxLines(s9xTYL_msg[ERR_ADD_CODE], 60);
				break;
				} else {
					sprintf(Cheat.c[Cheat.num_cheats-1].name,"cht%d",Cheat.num_cheats);
					menu_inputName(Cheat.c[Cheat.num_cheats-1].name);
					S9xEnableCheat(Cheat.num_cheats-1);
				}
			}
		}
	}
	retval=0;
	return retval;
}
int menu_selcode() {
	int i, sel = 0, cpt=0;
	int cheats_cur;
	int cheats_dispnum;
	const char *cheats_prevmsg_str = s9xTYL_msg[MENU_CHEATS_PREVPAGE];
	int cheats_prevmsg_len = strlen(cheats_prevmsg_str);
	if (!Cheat.num_cheats) return -1;
	if (cheats_first < 0 || cheats_first >= (int)Cheat.num_cheats) {
		cheats_first = 0;
	}
	for (;;) {
		menu_basic(1);
		cpt++;
		cheats_nextpage_available = (int)Cheat.num_cheats - cheats_first > 15;
		cheats_cur = cheats_first;
		cheats_dispnum = cheats_nextpage_available ? 15 : (int)Cheat.num_cheats - cheats_first;
		if (sel >= cheats_dispnum) sel = cheats_dispnum > 0 ? cheats_dispnum - 1 : 0;
		if (sel < 0) sel = 0;
		pgFillBox(280, 15, 479, 28 + cheats_dispnum * 10 + 3, COLOR_PIXEL_GROUND2); pgDrawFrame(280, 15, 479, 28 + cheats_dispnum * 10 + 3, COLOR_PIXEL_BORDER);
		mh_print(290, 18, cheats_prevmsg_str, cheats_first ? CHEATS_ACTIVE_COL : CHEATS_DISABLED_COL);
		mh_print(290 + cheats_prevmsg_len * 5, 18, " " SJIS_STAR, CHEATS_ACTIVE_COL);
		mh_print(290 + (cheats_prevmsg_len + 4) * 5, 18, s9xTYL_msg[MENU_CHEATS_NEXTPAGE],
		cheats_nextpage_available ? CHEATS_ACTIVE_COL : CHEATS_DISABLED_COL);
		for (i = 0; i < cheats_dispnum; i++) {
			if (i == sel)
				sprintf(str_tmp,"%c%s:%06X -> %02X",
					(cpt >> 2) & 1 ? '>' : ' ',
					Cheat.c[cheats_cur].name,
					Cheat.c[cheats_cur].address,
					Cheat.c[cheats_cur].byte);
			else
				sprintf(str_tmp,"%s:%06X -> %02X",
					Cheat.c[cheats_cur].name,
					Cheat.c[cheats_cur].address,
					Cheat.c[cheats_cur].byte);
			mh_print(290, 28+i*10, str_tmp, Cheat.c[cheats_cur].enabled ? CHEATS_ACTIVE_COL : CHEATS_DISABLED_COL);
			cheats_cur++;
		}
		if (new_pad & PSP_CTRL_UP) {
			if (sel) {
				sel--;
				os9x_beep1();
			}
		} else if (new_pad & PSP_CTRL_DOWN) {
			if (sel < cheats_dispnum - 1) {
				sel++;
				os9x_beep1();
			}
		} else	if (new_pad & PSP_CTRL_RTRIGGER){
			if (cheats_nextpage_available) {
				cheats_first += 15;
				sel = 0;
			}
		} else if (new_pad & PSP_CTRL_LTRIGGER){
			if (cheats_first >= 15) {
				cheats_first -= 15;
				sel = 0;
			} else {
				cheats_first = 0;
			}
		} else if (new_pad & os9x_btn_positive_code) {
			cheats_modified = 1;
			os9x_beep1();
			if (cheats_first + sel >= (int)Cheat.num_cheats) return -1;
			return cheats_first + sel;
		} else if (new_pad&os9x_btn_negative_code) {
			os9x_beep1();
			return -1;
		} else if (new_pad & PSP_CTRL_SELECT) {
			if (os9x_menumusic) {
				menu_stopmusic();
				menu_startmusic();
			}
		}  SNAPSHOT_CODE()
		//swap screen
		pgScreenFlipV2();
	}
	return -1;
}
int menu_disablecode(char *mode) {
	if (mode) {
		mode[0] = 0;
		return 0;
	}
	if (!Cheat.num_cheats) return 0;
	int sel = menu_selcode();
	if (sel < 0) return 0;
	S9xDisableCheat(sel);
	return 0;
}
int menu_enablecode(char *mode) {
	if (mode) {
		mode[0] = 0;
		return 0;
	}
	if (!Cheat.num_cheats) return 0;
	int sel = menu_selcode();
	if (sel < 0) return 0;
	S9xEnableCheat(sel);
	return 0;
}
int menu_removecode(char *mode) {
	if (mode) {
		mode[0] = 0;
		return 0;
	}
	if (!Cheat.num_cheats) return 0;
	int sel = menu_selcode();
	if (sel < 0) return 0;
	S9xDeleteCheat(sel);
	if (cheats_first >= (int)Cheat.num_cheats) {
		cheats_first = Cheat.num_cheats > 0 ? (((int)Cheat.num_cheats - 1) / 15) * 15 : 0;
	}
	return 0;
}
int menu_disableallcodes(char *mode) {
	int i;
	if (mode) {mode[0]=0;return 0;}
	if (!(Cheat.num_cheats)) return 0;
	for (i=0;i<Cheat.num_cheats;i++) S9xDisableCheat(i);
	cheats_modified=1;
	return 0;
}
int menu_enableallcodes(char *mode) {
	int i;
	if (mode) {mode[0]=0;return 0;}
	if (!(Cheat.num_cheats)) return 0;
	for (i=0;i<Cheat.num_cheats;i++) S9xEnableCheat(i);
	cheats_modified=1;
	return 0;
}
int menu_removeallcodes(char *mode) {
	if (mode) {mode[0]=0;return 0;}
	if (!(Cheat.num_cheats)) return 0;
	if (!inputBox(s9xTYL_msg[MENU_CHEATS_CONFIRMREMALL]))
		return 0;
	cheats_modified=1;
	S9xDeleteCheats();
	return 0;
}
#endif /* HOST_TEST_BUILD */
