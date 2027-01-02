/*
 * savedata_layout.c - Pure path-building / save-directory resolution.
 *
 * PSP/PSPSDK-free. Uses fs_port for directory probing.
 */

#include "savedata_layout.h"

#include "platform/fs_port.h"

#include <stdio.h>
#include <string.h>

int savedata_layout_join(char *out, size_t out_size,
                         const char *base, const char *leaf) {
    int n;
    if (out == NULL || out_size == 0 || base == NULL || leaf == NULL) {
        return -1;
    }
    n = snprintf(out, out_size, "%s%s", base, leaf);
    if (n < 0 || (size_t)n >= out_size) {
        out[out_size - 1] = '\0';
        return -1;
    }
    return 0;
}

int savedata_layout_default_saves(char *out, size_t out_size) {
    return savedata_layout_join(out, out_size, "ms0:/PSP/SAVEDATA/S9XTYLSAVES", "");
}

int savedata_layout_try_ef0(char *out, size_t out_size) {
    (void)out_size;
    if (out == NULL) {
        return 0;
    }
    if (out[0] == 'm' && out[1] == 's' && out[2] == '0' && out[3] == ':') {
        out[0] = 'e';
        out[1] = 'f';
        return 1;
    }
    return 0;
}

int savedata_layout_resolve_saves(char *out, size_t out_size,
                                  const char *launch_dir) {
    FsPortDir *dir;

    if (out == NULL || out_size == 0 || launch_dir == NULL) {
        return -1;
    }

    if (savedata_layout_join(out, out_size, launch_dir, "/SAVES") != 0) {
        return -1;
    }
    dir = fs_port_dir_open(out);
    if (dir != NULL) {
        fs_port_dir_close(dir);
        return 1;
    }

    if (savedata_layout_default_saves(out, out_size) != 0) {
        return -1;
    }
    dir = fs_port_dir_open(out);
    if (dir == NULL) {
        savedata_layout_try_ef0(out, out_size);
        dir = fs_port_dir_open(out);
    }
    if (dir != NULL) {
        fs_port_dir_close(dir);
        return 1;
    }

    /* Restore preferred default for the caller/UI flow. */
    savedata_layout_default_saves(out, out_size);
    return 0;
}
