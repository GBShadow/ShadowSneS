#ifndef SHADOWSNES_CORE_SAVEDATA_LAYOUT_H
#define SHADOWSNES_CORE_SAVEDATA_LAYOUT_H

/*
 * savedata_layout.h - Pure path-building / save-directory resolution.
 *
 * PSP/PSPSDK-free. Uses the link-time fs_port for directory probing.
 * Preserves ShadowSneS save layout:
 *   - "<launch_dir>/PROFILES"
 *   - "<launch_dir>/SAVES"
 *   - "ms0:/PSP/SAVEDATA/S9XTYLSAVES" (preferred fallback)
 *   - "ef0:/PSP/SAVEDATA/S9XTYLSAVES" (PSP Go fallback)
 */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Builds "<base><leaf>" (leaf should include the leading slash). */
int savedata_layout_join(char *out, size_t out_size,
                         const char *base, const char *leaf);

/* Writes the default portable saves path to out. */
int savedata_layout_default_saves(char *out, size_t out_size);

/* If out starts with "ms0:", rewrites it to "ef0:". Returns 1 if changed. */
int savedata_layout_try_ef0(char *out, size_t out_size);

/*
 * Resolves the saves directory.
 * Order: <launch_dir>/SAVES, ms0:/PSP/SAVEDATA/S9XTYLSAVES,
 *        ef0:/PSP/SAVEDATA/S9XTYLSAVES.
 * Returns 1 when an existing directory was found (out set to it),
 * 0 when none exists (out set to default ms0 path), -1 on invalid args.
 */
int savedata_layout_resolve_saves(char *out, size_t out_size,
                                  const char *launch_dir);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_CORE_SAVEDATA_LAYOUT_H */
