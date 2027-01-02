/*
 * library_state.c - Library global state and helpers.
 */

#include "library_internal.h"
#include <stdlib.h>
#include <psprtc.h>
#include <psppower.h>

/* Global state */
SceIoDirent file;
int nfiles = 0;
SceIoDirent files[MAX_ENTRY];
char jpeg_files[MAX_ENTRY];
int nfiles_jpeg = 0;
SceIoDirent files_jpeg[MAX_ENTRY];

char LastPath[MAXPATH] = "";
char FilerMsg[256] = "";
u16 *filer_bg = NULL;
SceKernelTimeval filer_next, filer_cur;

int g_view_mode = 0;
char g_query[LIB_META_QUERY_MAX] = "";
char g_genre_filter[LIB_META_FACET_MAX] = "";
char g_year_filter[8] = "";

int g_filtered_idx[MAX_ENTRY];
int g_filtered_count = 0;

char g_genres[MAX_FACETS][LIB_META_FACET_MAX];
int g_genre_count = 0;
char g_years[MAX_FACETS][8];
int g_year_count = 0;

static int g_lib_initialized = 0;

static void ensure_library_init(void)
{
    if (!g_lib_initialized) {
        g_lib_initialized = 1;
        cover_init(LaunchDir);
        metadata_init(LaunchDir);
        library_meta_init(SaveDir[0] ? SaveDir : LaunchDir);
    }
}

void library_ui_ensure_init(void)
{
    ensure_library_init();
}

static int cmp_dirent(const void *pa, const void *pb)
{
    const SceIoDirent *a = (const SceIoDirent *)pa;
    const SceIoDirent *b = (const SceIoDirent *)pb;
    return library_filter_cmp_entry(
        a->d_name, (a->d_stat.st_attr & FIO_SO_IFDIR) ? 1 : 0,
        b->d_name, (b->d_stat.st_attr & FIO_SO_IFDIR) ? 1 : 0);
}

void library_ui_sort(SceIoDirent *a, int left, int right)
{
    if (a == NULL || left >= right) return;
    qsort(a + left, (size_t)(right - left + 1), sizeof(SceIoDirent), cmp_dirent);
}

static int is_drive_root(const char *path)
{
    return (strcmp(path, "ms0:/") == 0 || strcmp(path, "ef0:/") == 0);
}

void library_ui_getDir(const char *path)
{
    int fd = 0;
    int b = 0;
    nfiles = 0;
    if (!is_drive_root(path)) {
        strcpy(files[nfiles].d_name, "..");
        files[nfiles].d_stat.st_attr = TYPE_DIR;
        nfiles++;
        b = 1;
    }
    fd = sceIoDopen(path);
    if (fd < 0) return;
    while (nfiles < MAX_ENTRY) {
        if (sceIoDread(fd, &files[nfiles]) <= 0) break;
        if (files[nfiles].d_name[0] == '.') continue;
        if (files[nfiles].d_stat.st_attr == TYPE_DIR ||
            (files[nfiles].d_stat.st_attr & FIO_SO_IFDIR)) {
            size_t len;
            if (!strcasecmp(files[nfiles].d_name, "covers")) continue;
            len = strlen(files[nfiles].d_name);
            if (len < sizeof(files[nfiles].d_name) - 1) {
                files[nfiles].d_name[len] = '/';
                files[nfiles].d_name[len + 1] = '\0';
            }
            nfiles++;
            continue;
        }
        if (library_filter_get_ext_id(files[nfiles].d_name) != EXT_UNKNOWN) {
            nfiles++;
        }
    }
    sceIoDclose(fd);
    if (b) library_ui_sort(files + 1, 0, nfiles - 2);
    else   library_ui_sort(files, 0, nfiles - 1);
}

void library_ui_getDirNoExt(const char *path)
{
    int fd = 0;
    int b = 0;
    nfiles = 0;
    if (!is_drive_root(path)) {
        strcpy(files[nfiles].d_name, "..");
        files[nfiles].d_stat.st_attr = TYPE_DIR;
        nfiles++;
        b = 1;
    }
    fd = sceIoDopen(path);
    if (fd < 0) return;
    while (nfiles < MAX_ENTRY) {
        if (sceIoDread(fd, &files[nfiles]) <= 0) break;
        if (files[nfiles].d_name[0] == '.') continue;
        if (files[nfiles].d_stat.st_attr == TYPE_DIR ||
            (files[nfiles].d_stat.st_attr & FIO_SO_IFDIR)) {
            size_t len = strlen(files[nfiles].d_name);
            if (len < sizeof(files[nfiles].d_name) - 1) {
                files[nfiles].d_name[len] = '/';
                files[nfiles].d_name[len + 1] = '\0';
            }
            nfiles++;
        }
    }
    sceIoDclose(fd);
    if (b) library_ui_sort(files + 1, 0, nfiles - 2);
    else   library_ui_sort(files, 0, nfiles - 1);
}

static void add_unique_genre(const char *g)
{
    int i;
    if (!g || !g[0] || g_genre_count >= MAX_FACETS) return;
    for (i = 0; i < g_genre_count; i++) {
        if (!strcasecmp(g_genres[i], g)) return;
    }
    snprintf(g_genres[g_genre_count++], LIB_META_FACET_MAX, "%s", g);
}

static void add_unique_year(const char *y)
{
    int i;
    if (!y || !y[0] || g_year_count >= MAX_FACETS) return;
    for (i = 0; i < g_year_count; i++) {
        if (!strcmp(g_years[i], y)) return;
    }
    snprintf(g_years[g_year_count++], 8, "%s", y);
}

void library_ui_rebuild_facets(const char *current_dir)
{
    int i;
    g_genre_count = 0;
    g_year_count = 0;
    for (i = 0; i < nfiles; i++) {
        const RomMetadata *meta;
        if (files[i].d_stat.st_attr & FIO_SO_IFDIR) continue;
        meta = metadata_get_for_rom(current_dir, files[i].d_name, 0);
        if (!meta) continue;
        if (meta->genre[0]) add_unique_genre(meta->genre);
        if (meta->year[0])  add_unique_year(meta->year);
    }
}

void library_ui_rebuild_filtered_list(const char *current_dir)
{
    int i;
    g_filtered_count = 0;
    for (i = 0; i < nfiles; i++) {
        int is_dir = (files[i].d_stat.st_attr & FIO_SO_IFDIR) ? 1 : 0;
        const char *rom_genre = NULL;
        const char *rom_year = NULL;
        if (is_dir) {
            if (g_view_mode == LIB_VIEW_ALL && !g_query[0] && !g_genre_filter[0] && !g_year_filter[0]) {
                g_filtered_idx[g_filtered_count++] = i;
            }
            continue;
        }
        if (g_genre_filter[0] || g_year_filter[0]) {
            const RomMetadata *meta = metadata_get_for_rom(current_dir, files[i].d_name, 0);
            if (meta) {
                rom_genre = meta->genre;
                rom_year = meta->year;
            }
        }
        if (library_meta_matches_filter(files[i].d_name, g_view_mode, g_query,
                                        g_genre_filter, g_year_filter, rom_genre, rom_year)) {
            g_filtered_idx[g_filtered_count++] = i;
        }
    }
}

int library_ui_has_active_filter(void)
{
    return library_filter_has_active(g_view_mode, g_query, g_genre_filter, g_year_filter);
}

void library_ui_buildbg(int is_library)
{
    unsigned short *dst = filer_bg;
    int y;
    (void)is_library;
    for (y = 0; y < 272; y++) {
        unsigned short *row = dst + y * 480;
        unsigned short col = (y < PIXEL_TOPBAR_H || y >= PIXEL_FOOTER_Y)
                             ? COLOR_PIXEL_GROUND2 : COLOR_PIXEL_GROUND;
        int x;
        for (x = 0; x < 480; x++) row[x] = col;
    }
    {
        int x;
        for (x = 0; x < 480; x++) {
            dst[(PIXEL_TOPBAR_H - 1) * 480 + x] = COLOR_PIXEL_BORDER;
            dst[PIXEL_FOOTER_Y * 480 + x] = COLOR_PIXEL_BORDER;
        }
    }
}

void library_ui_clamp_selection(int *sel, int *top, int count, int rows)
{
    library_filter_clamp_selection(sel, top, count, rows);
}

const char *library_ui_entry_badge(const SceIoDirent *ent)
{
    int is_dir = (ent && (ent->d_stat.st_attr & FIO_SO_IFDIR)) ? 1 : 0;
    const char *name = ent ? ent->d_name : "";
    return library_filter_entry_badge(name, is_dir);
}

const char *library_ui_entry_type_label(const SceIoDirent *ent)
{
    int is_dir = (ent && (ent->d_stat.st_attr & FIO_SO_IFDIR)) ? 1 : 0;
    const char *name = ent ? ent->d_name : "";
    return library_filter_entry_type_label(name, is_dir);
}

int filer_init(const char *msg, const char *path)
{
    snprintf(FilerMsg, sizeof(FilerMsg), "%s", msg ? msg : "");
    snprintf(LastPath, sizeof(LastPath), "%s", path ? path : "");
    memset(files, 0, sizeof(files));
    return 1;
}

void library_ui_truncate_ascii(const char *src, char *dst, size_t max_chars)
{
    size_t len;
    if (!src || !dst || max_chars == 0) return;
    len = strlen(src);
    if (len <= max_chars) {
        memcpy(dst, src, len + 1);
    } else if (max_chars > 3) {
        memcpy(dst, src, max_chars - 3);
        dst[max_chars - 3] = '.';
        dst[max_chars - 2] = '.';
        dst[max_chars - 1] = '.';
        dst[max_chars] = '\0';
    } else {
        memcpy(dst, src, max_chars);
        dst[max_chars] = '\0';
    }
}

void library_ui_strip_ext_copy(const char *src, char *dst, size_t dst_size)
{
    const char *dot;
    size_t len;
    if (!dst || dst_size == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    dot = strrchr(src, '.');
    len = (dot && dot > src) ? (size_t)(dot - src) : strlen(src);
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}


/* Keycap icons, 4x5 mini badge glyphs, and clock/battery HUD live in library_glyphs.c. */
