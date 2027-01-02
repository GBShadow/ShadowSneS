#ifndef SHADOWSNES_MENU_INPUTS_H
#define SHADOWSNES_MENU_INPUTS_H

#include "menu_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define INPUTSMENU_ITEMS 20
extern menu_time_t os9xpsp_inputsmenu[INPUTSMENU_ITEMS];
int show_inputsmenu(char *mode);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_INPUTS_H */
