#ifndef SHADOWSNES_MENU_SHELL_H
#define SHADOWSNES_MENU_SHELL_H

#include "menu_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MENU_XMB_ICONS_NB 8
#define MENU_XMB_CHEATS 6
#define MENU_XMB_ENTRIES_NB 49

typedef struct {
	int menu_family_id;
	int icon_handle;
	int state;
	int menu_entries_nb;
	/* char label[32]; */
	int label_id;
} menu_xmb_icon_t;

typedef struct {
	int menu_family_id;
	int menu_id;
	int (*menu_func)(char *mode);
	/* char label[32]; */
	int label_id;
	int help_id;
} menu_xmb_entry_t;

extern menu_xmb_icon_t menu_xmb_icons[MENU_XMB_ICONS_NB];
extern menu_xmb_entry_t menu_xmb_entries[MENU_XMB_ENTRIES_NB];
extern int menu_current_xmb_index;
extern int menu_current_xmb_index_entry[MENU_XMB_ICONS_NB];

int menu_buildbg(void);
void show_bg(u16 *src);
void menu_basic(int selected);
int root_menu(void);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_MENU_SHELL_H */
