/*
 * app_paths.h - Pure path-contract types for ShadowSneS.
 *
 * This header is PSP/PSPSDK-free so it can be compiled and tested on host.
 * It captures the ownership and layout of path buffers currently stored as
 * globals in psp/psp.cpp (LaunchDir, SaveDir, romPath).
 *
 * Ownership: caller owns the struct storage. Strings are fixed-size buffers,
 * always NUL-terminated by the code that writes them.
 */
#ifndef SHADOWSNES_CORE_APP_PATHS_H
#define SHADOWSNES_CORE_APP_PATHS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Maximum path length used by legacy PSP path globals. */
enum { APP_PATH_MAX = 256 };

/*
 * AppPaths groups filesystem path roots used by the emulator frontend.
 *
 * launch_dir: directory containing the EBOOT / emulator assets.
 * save_dir:   runtime save directory (S9XTYLSAVES or fallback).
 * rom_dir:    current ROM browser directory (ends with '/').
 */
typedef struct AppPaths {
    char launch_dir[APP_PATH_MAX];
    char save_dir[APP_PATH_MAX];
    char rom_dir[APP_PATH_MAX];
} AppPaths;

/* Initialize paths with empty strings. */
static inline void app_paths_init(AppPaths *paths) {
    if (paths == NULL) {
        return;
    }
    paths->launch_dir[0] = '\0';
    paths->save_dir[0] = '\0';
    paths->rom_dir[0] = '\0';
}

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_CORE_APP_PATHS_H */
