/*
 * fs_port_psp.c - Minimal PSP adapter for fs_port (directory probing).
 *
 * Implements only the symbols needed by savedata_layout for now.
 */

#include "fs_port.h"

#include <pspiofilemgr.h>
#include <stdlib.h>

struct FsPortDir {
    SceUID fd;
};

int fs_port_stat(const char *path, FsPortStat *out_stat) {
    SceIoStat st;
    if (path == NULL || out_stat == NULL) {
        return FS_PORT_ERR_INVALID_ARG;
    }
    if (sceIoGetstat(path, &st) < 0) {
        return FS_PORT_ERR_NOT_FOUND;
    }
    out_stat->size_bytes = (unsigned int)st.st_size;
    out_stat->mode = (unsigned int)st.st_mode;
    out_stat->is_directory = FIO_S_ISDIR(st.st_mode) ? 1 : 0;
    out_stat->is_regular = FIO_S_ISREG(st.st_mode) ? 1 : 0;
    return FS_PORT_OK;
}

int fs_port_mkdir(const char *path) {
    int rc;
    if (path == NULL) {
        return FS_PORT_ERR_INVALID_ARG;
    }
    rc = sceIoMkdir(path, 0777);
    if (rc < 0) {
        return FS_PORT_ERR_IO;
    }
    return FS_PORT_OK;
}

int fs_port_remove(const char *path) {
    if (path == NULL) {
        return FS_PORT_ERR_INVALID_ARG;
    }
    return sceIoRemove(path) < 0 ? FS_PORT_ERR_IO : FS_PORT_OK;
}

int fs_port_rename(const char *old_path, const char *new_path) {
    if (old_path == NULL || new_path == NULL) {
        return FS_PORT_ERR_INVALID_ARG;
    }
    return sceIoRename(old_path, new_path) < 0 ? FS_PORT_ERR_IO : FS_PORT_OK;
}

FsPortFile *fs_port_open(const char *path, int flags, int mode) {
    (void)path; (void)flags; (void)mode;
    return NULL;
}

int fs_port_read(FsPortFile *file, void *buffer, unsigned int size) {
    (void)file; (void)buffer; (void)size;
    return FS_PORT_ERR_IO;
}

int fs_port_write(FsPortFile *file, const void *buffer, unsigned int size) {
    (void)file; (void)buffer; (void)size;
    return FS_PORT_ERR_IO;
}

int fs_port_seek(FsPortFile *file, int offset, int whence) {
    (void)file; (void)offset; (void)whence;
    return FS_PORT_ERR_IO;
}

int fs_port_close(FsPortFile *file) {
    (void)file;
    return FS_PORT_ERR_IO;
}

FsPortDir *fs_port_dir_open(const char *path) {
    SceUID fd;
    FsPortDir *dir;
    if (path == NULL) {
        return NULL;
    }
    fd = sceIoDopen(path);
    if (fd < 0) {
        return NULL;
    }
    dir = (FsPortDir *)malloc(sizeof(FsPortDir));
    if (dir == NULL) {
        sceIoDclose(fd);
        return NULL;
    }
    dir->fd = fd;
    return dir;
}

int fs_port_dir_read(FsPortDir *dir, FsPortDirent *out_entry) {
    (void)dir; (void)out_entry;
    return FS_PORT_ERR_IO;
}

int fs_port_dir_close(FsPortDir *dir) {
    int rc;
    if (dir == NULL) {
        return FS_PORT_ERR_INVALID_ARG;
    }
    rc = sceIoDclose(dir->fd);
    free(dir);
    return rc < 0 ? FS_PORT_ERR_IO : FS_PORT_OK;
}
