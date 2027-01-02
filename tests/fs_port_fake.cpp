/*
 * fs_port_fake.c - Minimal fs_port fake for host unit tests.
 *
 * Records directory open/close calls and can be configured to succeed
 * only for a specific path.
 */

#include "platform/fs_port.h"

#include <stdlib.h>
#include <string.h>

extern "C" {

#define FS_PORT_FAKE_MAX_CALLS 32

struct FsPortDir {
    int fd;
    char path[256];
};

static char g_succeed_path[256];
static char g_open_paths[FS_PORT_FAKE_MAX_CALLS][256];
static int g_open_fds[FS_PORT_FAKE_MAX_CALLS];
static int g_open_count;
static int g_close_fds[FS_PORT_FAKE_MAX_CALLS];
static int g_close_count;
static int g_next_fd = 100;

void fs_port_fake_reset(void) {
    memset(g_succeed_path, 0, sizeof(g_succeed_path));
    memset(g_open_paths, 0, sizeof(g_open_paths));
    memset(g_open_fds, 0, sizeof(g_open_fds));
    memset(g_close_fds, 0, sizeof(g_close_fds));
    g_open_count = 0;
    g_close_count = 0;
    g_next_fd = 100;
}

void fs_port_fake_set_succeed_path(const char *path) {
    if (path == NULL) {
        g_succeed_path[0] = '\0';
        return;
    }
    strncpy(g_succeed_path, path, sizeof(g_succeed_path) - 1);
    g_succeed_path[sizeof(g_succeed_path) - 1] = '\0';
}

int fs_port_fake_open_count(void) { return g_open_count; }
int fs_port_fake_close_count(void) { return g_close_count; }
const char *fs_port_fake_open_path(int idx) {
    if (idx < 0 || idx >= g_open_count) return "";
    return g_open_paths[idx];
}
int fs_port_fake_open_fd(int idx) {
    if (idx < 0 || idx >= g_open_count) return -1;
    return g_open_fds[idx];
}
int fs_port_fake_close_fd(int idx) {
    if (idx < 0 || idx >= g_close_count) return -1;
    return g_close_fds[idx];
}

FsPortDir *fs_port_dir_open(const char *path) {
    FsPortDir *dir;
    int fd = -1;
    int idx = g_open_count;
    if (idx < FS_PORT_FAKE_MAX_CALLS) {
        strncpy(g_open_paths[idx], path ? path : "", sizeof(g_open_paths[idx]) - 1);
        g_open_paths[idx][sizeof(g_open_paths[idx]) - 1] = '\0';
    }
    if (path != NULL && g_succeed_path[0] != '\0' && strcmp(path, g_succeed_path) == 0) {
        fd = g_next_fd++;
    }
    if (idx < FS_PORT_FAKE_MAX_CALLS) {
        g_open_fds[idx] = fd;
    }
    g_open_count++;
    if (fd < 0) {
        return NULL;
    }
    dir = (FsPortDir *)malloc(sizeof(FsPortDir));
    if (dir == NULL) {
        return NULL;
    }
    dir->fd = fd;
    strncpy(dir->path, path, sizeof(dir->path) - 1);
    dir->path[sizeof(dir->path) - 1] = '\0';
    return dir;
}

int fs_port_dir_close(FsPortDir *dir) {
    if (dir == NULL) {
        return FS_PORT_ERR_INVALID_ARG;
    }
    if (g_close_count < FS_PORT_FAKE_MAX_CALLS) {
        g_close_fds[g_close_count] = dir->fd;
    }
    g_close_count++;
    free(dir);
    return FS_PORT_OK;
}

/* Unused stubs for link completeness when needed. */
int fs_port_stat(const char *path, FsPortStat *out_stat) {
    (void)path; (void)out_stat; return FS_PORT_ERR_NOT_FOUND;
}
int fs_port_mkdir(const char *path) { (void)path; return FS_PORT_OK; }
int fs_port_remove(const char *path) { (void)path; return FS_PORT_OK; }
int fs_port_rename(const char *old_path, const char *new_path) {
    (void)old_path; (void)new_path; return FS_PORT_OK;
}
FsPortFile *fs_port_open(const char *path, int flags, int mode) {
    (void)path; (void)flags; (void)mode; return NULL;
}
int fs_port_read(FsPortFile *file, void *buffer, unsigned int size) {
    (void)file; (void)buffer; (void)size; return FS_PORT_ERR_IO;
}
int fs_port_write(FsPortFile *file, const void *buffer, unsigned int size) {
    (void)file; (void)buffer; (void)size; return FS_PORT_ERR_IO;
}
int fs_port_seek(FsPortFile *file, int offset, int whence) {
    (void)file; (void)offset; (void)whence; return FS_PORT_ERR_IO;
}
int fs_port_close(FsPortFile *file) { (void)file; return FS_PORT_ERR_IO; }
int fs_port_dir_read(FsPortDir *dir, FsPortDirent *out_entry) {
    (void)dir; (void)out_entry; return FS_PORT_ERR_IO;
}

} /* extern \"C\" */
