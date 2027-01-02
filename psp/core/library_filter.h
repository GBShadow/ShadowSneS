#ifndef SHADOWSNES_CORE_LIBRARY_FILTER_H
#define SHADOWSNES_CORE_LIBRARY_FILTER_H

/*
 * library_filter.h - Pure library filtering/sorting helpers for ShadowSneS.
 *
 * PSP/PSPSDK-free. Safe to compile and test on host.
 * Keeps PT-BR UI labels and SJIS-aware name handling.
 */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ROM/file extension ids used by the library view and filer.h compatibility. */
enum {
    EXT_SMC = 0,
    EXT_SFC,
    EXT_FIG,
    EXT_BIN,
    EXT_1,
    EXT_ZIP,
    EXT_SPC,
    EXT_TXT,
    EXT_UNKNOWN
};

void library_filter_sjis_copy(const char *name, char *out);
void library_filter_clamp_selection(int *sel, int *top, int count, int rows);
int library_filter_cmp_entry(const char *name_a, int is_dir_a,
                             const char *name_b, int is_dir_b);
int library_filter_get_ext_id(const char *path);
const char *library_filter_entry_badge(const char *name, int is_dir);
const char *library_filter_entry_type_label(const char *name, int is_dir);
int library_filter_has_active(int view_mode, const char *query,
                               const char *genre_filter, const char *year_filter);
int library_filter_dir_visible(int view_mode, int has_query, int has_genre,
                               int has_year);
const char *library_filter_view_mode_label(int view_mode);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_CORE_LIBRARY_FILTER_H */
