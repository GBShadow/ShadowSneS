#ifndef SHADOWSNES_LIBRARY_INTERNAL_H
#define SHADOWSNES_LIBRARY_INTERNAL_H

/*
 * Internal shared state/helpers for the ShadowSneS library feature modules.
 * Not part of the public filer.h API.
 */

#include "snes9x.h"
#include "psp.h"
#include "theme.h"
#include "filer.h"
#include "homehook.h"
#include "cover.h"
#include "metadata.h"
#include "library_meta.h"
#include "library_filter.h"
#include "library_modals.h"
#include "input_hal.h"

#include <time.h>

#define TITLE_COL       COLOR_PIXEL_ACCENT
#define PATH_COL        COLOR_PIXEL_MUTED
#define FILE_COL        COLOR_PIXEL_INK
#define DIR_COL         COLOR_PIXEL_ACCENT
#define SEL_COL         COLOR_PIXEL_FOCUS_FG
#define SELDIR_COL      COLOR_PIXEL_FOCUS_FG
#define INFOBAR_COL     COLOR_PIXEL_MUTED

#define MAXPATH         256
#define MAX_ENTRY       1024
#define LIB_ROWS        15
#define LIB_ROW_H       14
#define MAX_FACETS      64

enum {
    TYPE_DIR  = 0x10,
    TYPE_FILE = 0x20
};

#ifndef timercmp
#define timercmp(a, b, CMP) (((a)->tv_sec == (b)->tv_sec) ? ((a)->tv_usec CMP (b)->tv_usec) : ((a)->tv_sec CMP (b)->tv_sec))
#endif

extern SceIoDirent file;
extern int nfiles;
extern SceIoDirent files[MAX_ENTRY];

extern char jpeg_files[MAX_ENTRY];
extern int nfiles_jpeg;
extern SceIoDirent files_jpeg[MAX_ENTRY];

extern volatile int g_bSleep, g_bLoop;

extern int os9x_cpuclock, os9x_usballowed;
extern int os9x_lowbat, os9x_timezone, os9x_daylsavings;
extern char LaunchDir[256];
extern char SaveDir[256];
extern int os9x_language;
extern int os9x_netplay;
extern int os9x_btn_positive_code;
extern int os9x_btn_negative_code;
extern const char *os9x_btn_positive_str;
extern const char *os9x_btn_negative_str;
extern int bg_img_mul;

extern void show_background(int mul, int add);
extern void show_batteryinfo(void);
extern void show_usbinfo(void);
#ifdef __cplusplus
extern "C"
#endif
int psp_ExitCheck(void);
extern void show_bg(u16 *bg);

extern char LastPath[MAXPATH];
extern char FilerMsg[256];
extern u16 *filer_bg;

extern SceKernelTimeval filer_next, filer_cur;

/* Library filter state (owned by library_ui.c) */
extern int  g_view_mode;
extern char g_query[LIB_META_QUERY_MAX];
extern char g_genre_filter[LIB_META_FACET_MAX];
extern char g_year_filter[8];

extern int  g_filtered_idx[MAX_ENTRY];
extern int  g_filtered_count;

extern char g_genres[MAX_FACETS][LIB_META_FACET_MAX];
extern int  g_genre_count;
extern char g_years[MAX_FACETS][8];
extern int  g_year_count;

/* Shared helpers */
void library_ui_draw_key_hint(int *x, int y_icon, char kind, const char *label);
char library_ui_positive_key_kind(void);
char library_ui_negative_key_kind(void);
void library_ui_buildbg(int is_library);
void library_ui_rebuild_facets(const char *current_dir);
void library_ui_rebuild_filtered_list(const char *current_dir);
int  library_ui_has_active_filter(void);
void library_ui_getDir(const char *path);
void library_ui_getDirNoExt(const char *path);
void library_ui_clamp_selection(int *sel, int *top, int count, int rows);
const char *library_ui_entry_badge(const SceIoDirent *ent);
const char *library_ui_entry_type_label(const SceIoDirent *ent);
void library_ui_sort(SceIoDirent *a, int left, int right);
void library_ui_draw_entry_badge(int x, int y, const char *badge, int is_focused);
void library_ui_draw_clock_and_battery(int x, int y);
void library_ui_truncate_ascii(const char *src, char *dst, size_t max_chars);
void library_ui_strip_ext_copy(const char *src, char *dst, size_t dst_size);
void library_ui_ensure_init(void);

#endif /* SHADOWSNES_LIBRARY_INTERNAL_H */
