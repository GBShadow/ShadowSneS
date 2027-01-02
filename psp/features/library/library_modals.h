#ifndef SHADOWSNES_LIBRARY_MODALS_H
#define SHADOWSNES_LIBRARY_MODALS_H

#include <stddef.h>

#include <pspiofilemgr.h>

#ifdef __cplusplus
extern "C" {
#endif

void library_modals_run_ascii_search(char *query, size_t max_len);
int  library_modals_open_library_options(const char *current_dir,
                                         const SceIoDirent *selected_ent);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_LIBRARY_MODALS_H */
