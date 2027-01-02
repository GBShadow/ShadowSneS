#ifndef SHADOWSNES_LIBRARY_UI_H
#define SHADOWSNES_LIBRARY_UI_H

#include "filer.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Public entry points live in filer.h (getFilePath, getNoExtFilePath, filer_init). */
void library_ui_init_globals(void);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_LIBRARY_UI_H */
