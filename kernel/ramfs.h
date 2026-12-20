#ifndef FLUIDOS_RAMFS_H
#define FLUIDOS_RAMFS_H
#include <stdint.h>

#define RAMFS_NODES 64
#define RAMFS_NAME 32
#define RAMFS_FILE_SIZE 1024
#define RAMFS_EXEC_SIZE 8192
#define RAMFS_PROGRAM_SLOTS 4
#define RAMFS_ROOT 0
#define RAMFS_VISIBLE_NODES (RAMFS_NODES + 2)
#define RAMFS_NODE_HEADER_SIZE (10 + RAMFS_NAME)
#define RAMFS_IMAGE_SIZE (RAMFS_NODES * (RAMFS_NODE_HEADER_SIZE + RAMFS_FILE_SIZE + 1) + RAMFS_PROGRAM_SLOTS * RAMFS_EXEC_SIZE)

typedef enum {
    FS_OK, FS_NOT_FOUND, FS_NOT_DIRECTORY, FS_EXISTS, FS_FULL,
    FS_BAD_PATH, FS_IS_DIRECTORY, FS_TOO_LARGE, FS_NOT_EMPTY, FS_BUSY, FS_READ_ONLY
} fs_result_t;

typedef struct {
    int used, directory;
    uint32_t parent, size;
    char name[RAMFS_NAME];
    char data[RAMFS_FILE_SIZE + 1];
} fs_node_t;

void ramfs_init(void);
fs_result_t ramfs_lookup(uint32_t cwd, const char *path, uint32_t *node);
fs_result_t ramfs_create(uint32_t cwd, const char *path, int directory);
fs_result_t ramfs_write(uint32_t cwd, const char *path, const char *text, int append);
fs_result_t ramfs_write_bytes(uint32_t cwd, const char *path, const uint8_t *data, uint32_t size);
fs_result_t ramfs_append_bytes(uint32_t cwd, const char *path, const uint8_t *data, uint32_t size);
fs_result_t ramfs_remove(uint32_t cwd, const char *path);
fs_result_t ramfs_rmdir(uint32_t cwd, const char *path);
fs_result_t ramfs_copy(uint32_t cwd, const char *source, const char *destination);
fs_result_t ramfs_move(uint32_t cwd, const char *source, const char *destination);
void ramfs_change_directory(uint32_t old_directory, uint32_t new_directory);
const fs_node_t *ramfs_node(uint32_t index);
const char *ramfs_error(fs_result_t result);
void ramfs_export(uint8_t *image);
int ramfs_import(const uint8_t *image);
int ramfs_mount_program(const uint8_t *data, uint32_t size);
const uint8_t *ramfs_bytes(uint32_t index, uint32_t *size);
int ramfs_is_program(uint32_t index);
#endif
