#pragma once

#include <stddef.h>
#include <stdint.h>

#define VFS_MAX_FILES 128u
#define VFS_MAX_PATH 256u

typedef struct {
    const char *data;
    size_t size;
} vfs_file_t;

int vfs_mount_ustar(const void *archive, size_t size);
int vfs_read_file(const char *path, vfs_file_t *file);
size_t vfs_file_count(void);
