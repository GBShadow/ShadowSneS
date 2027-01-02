#ifndef SHADOWSNES_MENU_OPTIONS_AUDIO_MISC_H
#define SHADOWSNES_MENU_OPTIONS_AUDIO_MISC_H

#include "menu_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

void show_batteryinfo(void);
void show_usbinfo(void);
int menu_clockspeed(char *mode);
int menu_soundmode(char *mode);
int menu_soundfreq(char *mode);
int menu_soundvolume(char *mode);
int menu_apuratio(char *mode);
int menu_autosaveUpdSRAM(char *mode);
int menu_menumusic(char *mode);
int menu_menufx(char *mode);
int menu_menupadbeep(char *mode);
int menu_autostart(char *mode);
int menu_osk(char *mode);
int menu_autosavetimer(char *mode);
int menu_swapbg(char *mode);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_OPTIONS_AUDIO_MISC_H */