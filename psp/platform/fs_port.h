/*
 * fs_port.h - Minimal link-time filesystem port for ShadowSneS.
 *
 * This header is PSP/PSPSDK-free. Adapters provide the implementations:
 * - PSP adapter: maps to sceIo* calls.
 * - Host/test adapter: maps to stdio/POSIX or in-memory fakes.
 *
 * Error codes: functions return 0 on success and a negative value on failure
 * (FS_PORT_ERR_*). Size-returning read/write functions return bytes >= 0 on
 * success or a negative FS_PORT_ERR_* value on failure.
 *
 * Ownership: callers own buffers and path strings. Paths are NUL-terminated
 * UTF-8/ASCII strings. The port does not allocate memory.
 */
#ifndef SHADOWSNES_PLATFORM_FS_PORT_H
#define SHADOWSNES_PLATFORM_FS_PORT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    FS_PORT_OK = 0,
    FS_PORT_ERR_IO = -1,
    FS_PORT_ERR_NOT_FOUND = -2,
    FS_PORT_ERR_ALREADY_EXISTS = -3,
    FS_PORT_ERR_INVALID_ARG = -4,
    FS_PORT_ERR_NO_SPACE = -5
};

/* File open flags (bitmask). */
enum {
    FS_PORT_O_READ = 0x0001,
    FS_PORT_O_WRITE = 0x0002,
    FS_PORT_O_CREATE = 0x0200,
    FS_PORT_O_TRUNC = 0x0400,
    FS_PORT_O_APPEND = 0x0100
};

/* Seek origins, matching common C semantics. */
enum {
    FS_PORT_SEEK_SET = 0,
    FS_PORT_SEEK_CUR = 1,
    FS_PORT_SEEK_END = 2
};

/* Opaque file handle; implementation defines the concrete type. */
typedef struct FsPortFile FsPortFile;
typedef struct FsPortDir FsPortDir;

/* Minimal stat information without PSPSDK types. */
typedef struct FsPortStat {
    unsigned int size_bytes;
    unsigned int mode;
    int is_directory;
    int is_regular;
} FsPortStat;

/* Directory entry name returned by fs_port_dir_read(). */
typedef struct FsPortDirent {
    char name[256];
    FsPortStat stat;
} FsPortDirent;

/* Returns FS_PORT_OK when the path exists, or FS_PORT_ERR_NOT_FOUND. */
int fs_port_stat(const char *path, FsPortStat *out_stat);

/* Creates a directory. Returns FS_PORT_OK or FS_PORT_ERR_ALREADY_EXISTS. */
int fs_port_mkdir(const char *path);

/* Removes a file. Returns FS_PORT_OK or negative error. */
int fs_port_remove(const char *path);

/* Renames/moves a path. Returns FS_PORT_OK or negative error. */
int fs_port_rename(const char *old_path, const char *new_path);

/* Opens a file. Returns handle on success, NULL on failure. */
FsPortFile *fs_port_open(const char *path, int flags, int mode);

/* Reads up to size bytes. Returns bytes read (>=0) or negative error. */
int fs_port_read(FsPortFile *file, void *buffer, unsigned int size);

/* Writes size bytes. Returns bytes written (>=0) or negative error. */
int fs_port_write(FsPortFile *file, const void *buffer, unsigned int size);

/* Seeks and returns resulting offset (>=0) or negative error. */
int fs_port_seek(FsPortFile *file, int offset, int whence);

/* Closes a file. Returns FS_PORT_OK or negative error. */
int fs_port_close(FsPortFile *file);

/* Opens a directory for iteration. Returns NULL on failure. */
FsPortDir *fs_port_dir_open(const char *path);

/* Reads next directory entry. Returns 1 on entry, 0 on end, negative on error. */
int fs_port_dir_read(FsPortDir *dir, FsPortDirent *out_entry);

/* Closes a directory. Returns FS_PORT_OK or negative error. */
int fs_port_dir_close(FsPortDir *dir);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_PLATFORM_FS_PORT_H */
