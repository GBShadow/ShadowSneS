/*
 * library_filter.c - Pure library filtering/sorting helpers for ShadowSneS.
 *
 * PSP/PSPSDK-free. Extracted from psp/filer.c.
 */

#include "library_filter.h"

#include <string.h>

#include "library_meta.h"

void library_filter_sjis_copy(const char *name, char *out)
{
    unsigned char ca;
    size_t i, len;

    if (!name || !out) {
        if (out) out[0] = '\0';
        return;
    }

    len = strlen(name);
    for (i = 0; i <= len; i++) {
        ca = (unsigned char)name[i];
        if (((0x81 <= ca) && (ca <= 0x9f)) || ((0xe0 <= ca) && (ca <= 0xef))) {
            out[i] = (char)ca;
            if (i < len) {
                i++;
                out[i] = name[i];
            }
        } else {
            if (ca >= 'a' && ca <= 'z') ca -= 0x20;
            out[i] = (char)ca;
        }
    }
}

void library_filter_clamp_selection(int *sel, int *top, int count, int rows)
{
    if (!sel || !top) return;
    if (count <= 0) {
        *sel = 0;
        *top = 0;
        return;
    }
    if (*top > count - rows) *top = count - rows;
    if (*top < 0) *top = 0;
    if (*sel >= count) *sel = 0;
    if (*sel < 0) *sel = count - 1;
    if (*sel >= *top + rows) *top = *sel - rows + 1;
    if (*sel < *top) *top = *sel;
}

static int ascii_case_insensitive_eq(char a, char b)
{
    unsigned char ca = (unsigned char)a;
    unsigned char cb = (unsigned char)b;
    if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca - 'A' + 'a');
    if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb - 'A' + 'a');
    return ca == cb;
}

static int strcasecmp_local(const char *a, const char *b)
{
    if (!a || !b) return (a == b) ? 0 : (a ? 1 : -1);
    while (*a && *b) {
        if (!ascii_case_insensitive_eq(*a, *b)) {
            unsigned char ca = (unsigned char)*a;
            unsigned char cb = (unsigned char)*b;
            if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca - 'A' + 'a');
            if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb - 'A' + 'a');
            return (int)ca - (int)cb;
        }
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

int library_filter_cmp_entry(const char *name_a, int is_dir_a,
                             const char *name_b, int is_dir_b)
{
    unsigned char file1[0x108];
    unsigned char file2[0x108];
    int i, n, ret;

    if (is_dir_a != is_dir_b) {
        return is_dir_a ? -1 : 1;
    }
    if (!name_a) name_a = "";
    if (!name_b) name_b = "";

    library_filter_sjis_copy(name_a, (char *)file1);
    library_filter_sjis_copy(name_b, (char *)file2);

    n = (int)strlen((char *)file1);
    for (i = 0; i <= n; i++) {
        unsigned char ca = file1[i];
        unsigned char cb = file2[i];
        ret = (int)ca - (int)cb;
        if (ret != 0) return ret;
    }
    return 0;
}

static const struct {
    const char *ext;
    int id;
} k_extensions[] = {
    { "zip", EXT_ZIP },
    { "smc", EXT_SMC },
    { "sfc", EXT_SFC },
    { "fig", EXT_FIG },
    { "bin", EXT_BIN },
    { "1",   EXT_1   },
    { "spc", EXT_SPC },
    { "txt", EXT_TXT },
    { NULL,  EXT_UNKNOWN }
};

int library_filter_get_ext_id(const char *path)
{
    const char *dot;
    int i;

    if (!path) return EXT_UNKNOWN;
    dot = strrchr(path, '.');
    if (!dot) return EXT_UNKNOWN;
    dot++;
    for (i = 0; k_extensions[i].ext != NULL; i++) {
        if (strcasecmp_local(k_extensions[i].ext, dot) == 0) {
            return k_extensions[i].id;
        }
    }
    return EXT_UNKNOWN;
}

const char *library_filter_entry_badge(const char *name, int is_dir)
{
    int ext;
    if (is_dir) return "DIR";
    ext = library_filter_get_ext_id(name);
    switch (ext) {
        case EXT_ZIP: return "ZIP";
        case EXT_SPC: return "SPC";
        case EXT_TXT: return "TXT";
        default:      return "SFC";
    }
}

const char *library_filter_entry_type_label(const char *name, int is_dir)
{
    int ext;
    if (is_dir) return "Tipo: Pasta";
    ext = library_filter_get_ext_id(name);
    switch (ext) {
        case EXT_ZIP: return "Tipo: ROM ZIP";
        case EXT_SPC: return "Tipo: Audio SPC";
        case EXT_TXT: return "Tipo: Arquivo Texto";
        default:      return "Tipo: ROM SNES";
    }
}

int library_filter_has_active(int view_mode, const char *query,
                               const char *genre_filter, const char *year_filter)
{
    return (view_mode != LIB_VIEW_ALL) ||
           (query && query[0]) ||
           (genre_filter && genre_filter[0]) ||
           (year_filter && year_filter[0]);
}

int library_filter_dir_visible(int view_mode, int has_query, int has_genre,
                               int has_year)
{
    return (view_mode == LIB_VIEW_ALL && !has_query && !has_genre && !has_year);
}

const char *library_filter_view_mode_label(int view_mode)
{
    switch (view_mode) {
        case LIB_VIEW_FAVORITES: return "Favoritos";
        case LIB_VIEW_RECENT:    return "Recentes";
        default:                 return "Todos";
    }
}
