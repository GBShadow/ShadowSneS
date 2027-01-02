#ifndef SHADOWSNES_MENU_CHEATS_H
#define SHADOWSNES_MENU_CHEATS_H

#include "menu_internal.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void menu_osk_decode_to_sjis_clamped(const unsigned short *outtext, char *name, size_t max_chars);
void menu_inputName(char *name);
int menu_addRAWcode(char *mode);
int menu_addGGcode(char *mode);
int menu_addPARcode(char *mode);
int menu_addGFcode(char *mode);
int menu_selcode(void);
int menu_disablecode(char *mode);
int menu_enablecode(char *mode);
int menu_removecode(char *mode);
int menu_disableallcodes(char *mode);
int menu_enableallcodes(char *mode);
int menu_removeallcodes(char *mode);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_CHEATS_H */
