#ifndef SHADOWSNES_MENU_STATE_BROWSER_H
#define SHADOWSNES_MENU_STATE_BROWSER_H

#include "menu_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int state_slot;
extern int slot_occupied;

int savestate(void);
int loadstate(void);
int deletestate(void);
int menu_loadstate(char *mode);
int menu_savestate(char *mode);
int menu_deletestate(char *mode);
int menu_importstate(char *mode);
int menu_exportS9Xstate(char *mode);
int menu_autosavetimer(char *mode);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_STATE_BROWSER_H */