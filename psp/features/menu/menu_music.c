/*
 * menu_music.c - Menu music picker/player slice (Phase 4A, T18).
 */
#include "menu_music.h"

#include <stdlib.h>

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
#include <sys/time.h>
#endif

/* Music state (externed in menu_music.h). */
int menu_music = 0;
int menu_musiclen = 0;
char *menu_musicdata = 0;
int menu_musicidx = -1;
int menu_music_panel_pos = 0, menu_music_panel_mode = 0, menu_music_panel_size = 0;
char menu_music_songname[33], menu_music_gametitle[33], menu_music_author[33];

int menu_pick_music_index(int count, int cur_idx, int random_mode) {
	if (count <= 0) return -1;
	if (count == 1) return 0;
	if (random_mode == 1) {
		int num = rand() % count;
		if (num == cur_idx) num = (num + 1) % count;
		return num;
	}
	if (cur_idx < 0 || cur_idx >= count - 1) return 0;
	return cur_idx + 1;
}

#ifndef HOST_TEST_BUILD
void menu_startmusic(void){
	unzFile zip_file;
	unz_file_info unzinfo;

	int l;
	sprintf(str_tmp,"%s/DATA/music.zip",LaunchDir);

	zip_file = 0;
	menu_music=0;

	zip_file = unzOpen(str_tmp);
	if (zip_file) {
		unz_global_info pglobal_info;
		int num;
		SceKernelTimeval now;
		sceKernelLibcGettimeofday( &now, 0 );
		srand((now.tv_usec+now.tv_sec*1000000));

		if (unzGetGlobalInfo(zip_file,&pglobal_info) != UNZ_OK || pglobal_info.number_entry <= 0) {
			unzClose(zip_file);
			return;
		}
		num = menu_pick_music_index((int)pglobal_info.number_entry, menu_musicidx, os9x_menumusic);
		if (num < 0) {
			unzClose(zip_file);
			return;
		}
		menu_musicidx = num;

		unzGoToFirstFile(zip_file);
		while (num--) {
			unzGoToNextFile(zip_file);
		}
		if (unzGetCurrentFileInfo(zip_file, &unzinfo, str_tmp, sizeof(str_tmp), NULL, 0, NULL, 0) != UNZ_OK) {
			unzClose(zip_file);
			return;
		}
		unzOpenCurrentFile (zip_file);



		menu_musiclen = unzinfo.uncompressed_size;
		menu_musicdata = (char *)malloc(menu_musiclen);
		if (!menu_musicdata) {
			unzCloseCurrentFile(zip_file);
			unzClose(zip_file);
			return;
		}
		unzReadCurrentFile(zip_file,(void*)menu_musicdata, menu_musiclen, NULL);
    unzCloseCurrentFile (zip_file);
    unzClose (zip_file);

		menu_music=1;
#ifndef ME_SOUND
		scePowerSetClockFrequency(300,300,150);
#endif
		OSPC_PlayBuffer(menu_musicdata,menu_musiclen,1,MAXVOLUME*2/3);

		if (strlen(OSPC_GameTitle())) strcpy(menu_music_gametitle,OSPC_GameTitle());
		else strncpy(menu_music_gametitle,str_tmp,33);
		if (strlen(OSPC_SongName())) strcpy(menu_music_songname,OSPC_SongName());
		else strcpy(menu_music_songname, s9xTYL_msg[MENU_MISC_BGMUSIC_UNKNOWN]);
		if (strlen(OSPC_Author())) strcpy(menu_music_author,OSPC_Author());
		else strcpy(menu_music_author, s9xTYL_msg[MENU_MISC_BGMUSIC_UNKNOWN]);

		menu_music_panel_size = mh_length(menu_music_gametitle) + mh_length(s9xTYL_msg[MENU_MISC_BGMUSIC_GAMETITLE]) + 10;
		l = mh_length(menu_music_songname) + mh_length(s9xTYL_msg[MENU_MISC_BGMUSIC_TITLE]) + 12;
		if (l>menu_music_panel_size) menu_music_panel_size=l;
		l = mh_length(menu_music_author) + mh_length(s9xTYL_msg[MENU_MISC_BGMUSIC_AUTHOR]) + 12;
		if (l>menu_music_panel_size) menu_music_panel_size=l;

		menu_music_panel_pos=-menu_music_panel_size;
		menu_music_panel_mode=1;
		menu_cnt3=0;
	}
}

void menu_stopmusic(void) {
	if (!menu_music) return;
	OSPC_StopPlay();
	free(menu_musicdata);
	menu_music=0;
#ifndef ME_SOUND
	scePowerSetClockFrequency(222,222,111);
#endif
}

#endif /* HOST_TEST_BUILD */
