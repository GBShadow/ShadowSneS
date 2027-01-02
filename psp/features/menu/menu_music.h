#ifndef SHADOWSNES_MENU_MUSIC_H
#define SHADOWSNES_MENU_MUSIC_H

#include "menu_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Music state (defined in menu_music.c). */
extern int menu_music;
extern int menu_musiclen;
extern char *menu_musicdata;
extern int menu_musicidx;
extern int menu_music_panel_pos, menu_music_panel_mode, menu_music_panel_size;
extern char menu_music_songname[33], menu_music_gametitle[33], menu_music_author[33];

int menu_pick_music_index(int count, int cur_idx, int random_mode);
void menu_startmusic(void);
void menu_stopmusic(void);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_MUSIC_H */
