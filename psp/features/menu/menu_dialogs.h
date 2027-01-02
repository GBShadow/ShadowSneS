#ifndef SHADOWSNES_MENU_DIALOGS_H
#define SHADOWSNES_MENU_DIALOGS_H

#include "menu_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

void menu_alertmsg(const char *msg);
int menu_exitemu(char *mode);
int menu_reset(char *mode);
int menu_browser(char *mode);
int menu_snapshot(char *mode);
int menu_savedefaultsetting(char *mode);
int menu_emulinput(char *mode);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_DIALOGS_H */
