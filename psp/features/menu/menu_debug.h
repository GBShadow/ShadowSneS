#ifndef SHADOWSNES_MENU_DEBUG_H
#define SHADOWSNES_MENU_DEBUG_H

#include "menu_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DEBUGMENU_ITEMS 20
extern menu_time_t os9xpsp_debugmenu[DEBUGMENU_ITEMS];
int show_debugmenu(char *mode);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_DEBUG_H */
