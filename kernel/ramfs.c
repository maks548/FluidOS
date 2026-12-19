#include "ramfs.h"

static fs_node_t nodes[RAMFS_NODES];
static fs_node_t staging[RAMFS_NODES];
static uint32_t directory_users[RAMFS_NODES];
static fs_node_t program_nodes[2];
static const uint8_t *program_data;
static uint32_t program_parent, program_size;
static int program_mounted;

const fs_node_t *ramfs_node(uint32_t index) {
    if (program_mounted && index == RAMFS_NODES + 1) return &program_nodes[1];
    if (program_mounted && index == RAMFS_NODES && program_parent == RAMFS_NODES)
        return &program_nodes[0];
    return index < RAMFS_NODES && nodes[index].used ? &nodes[index] : 0;
}

static int same_name(const char *a, const char *b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static uint32_t child(uint32_t parent, const char *name) {
    if (program_mounted && parent == program_parent && same_name(name, "hello"))
        return RAMFS_NODES + 1;
    if (program_mounted && program_parent == RAMFS_NODES && parent == RAMFS_ROOT &&
        same_name(name, "bin")) return RAMFS_NODES;
    for (uint32_t i = 1; i < RAMFS_NODES; ++i)
        if (nodes[i].used && nodes[i].parent == parent && same_name(nodes[i].name, name))
            return i;
    return RAMFS_VISIBLE_NODES;
}

int ramfs_mount_program(const uint8_t *data, uint32_t size) {
    if (!data || !size || program_mounted) return 0;
    uint32_t bin = child(RAMFS_ROOT, "bin");
    if (bin != RAMFS_VISIBLE_NODES && !ramfs_node(bin)->directory) return 0;
    if (bin != RAMFS_VISIBLE_NODES && child(bin, "hello") != RAMFS_VISIBLE_NODES) return 0;
    program_parent = bin == RAMFS_VISIBLE_NODES ? RAMFS_NODES : bin;
    program_nodes[0].used = program_nodes[0].directory = 1;
    program_nodes[0].parent = RAMFS_ROOT;
    program_nodes[0].size = 0;
    const char bin_name[] = "bin", hello_name[] = "hello";
    for (unsigned int i = 0; i < sizeof(bin_name); ++i) program_nodes[0].name[i] = bin_name[i];
    program_nodes[1].used = 1;
    program_nodes[1].directory = 0;
    program_nodes[1].parent = program_parent;
    program_nodes[1].size = size;
    for (unsigned int i = 0; i < sizeof(hello_name); ++i) program_nodes[1].name[i] = hello_name[i];
    program_data = data;
    program_size = size;
    program_mounted = 1;
    return 1;
}

int ramfs_is_program(uint32_t index) { return program_mounted && index == RAMFS_NODES + 1; }

const uint8_t *ramfs_bytes(uint32_t index, uint32_t *size) {
    if (ramfs_is_program(index)) { *size = program_size; return program_data; }
    if (index >= RAMFS_NODES || !nodes[index].used || nodes[index].directory) return 0;
    *size = nodes[index].size;
    return (const uint8_t *)nodes[index].data;
}

/* In parent mode return the directory and final name without looking it up. */
static fs_result_t walk(uint32_t cwd, const char *path, int parent_mode,
                        uint32_t *result, char *final_name) {
    if (!path || !*path || !ramfs_node(cwd) || !ramfs_node(cwd)->directory) return FS_BAD_PATH;
    uint32_t current = *path == '/' ? RAMFS_ROOT : cwd;
    while (*path == '/') ++path;
    if (!*path) {
        if (parent_mode) return FS_BAD_PATH;
        *result = current;
        return FS_OK;
    }
    for (;;) {
        char name[RAMFS_NAME];
        uint32_t length = 0;
        while (*path && *path != '/') {
            if (length == RAMFS_NAME - 1) return FS_BAD_PATH;
            name[length++] = *path++;
        }
        name[length] = '\0';
        int slash = *path == '/';
        while (*path == '/') ++path;
        if (!ramfs_node(current)->directory) return FS_NOT_DIRECTORY;
        if (!*path && parent_mode) {
            if (same_name(name, ".") || same_name(name, "..")) return FS_BAD_PATH;
            for (uint32_t i = 0; i <= length; ++i) final_name[i] = name[i];
            *result = current;
            return FS_OK;
        }
        if (same_name(name, "..")) current = ramfs_node(current)->parent;
        else if (!same_name(name, ".")) {
            current = child(current, name);
            if (current == RAMFS_VISIBLE_NODES) return FS_NOT_FOUND;
        }
        if (!*path) {
            if (slash && !ramfs_node(current)->directory) return FS_NOT_DIRECTORY;
            *result = current;
            return FS_OK;
        }
    }
}

fs_result_t ramfs_lookup(uint32_t cwd, const char *path, uint32_t *node) {
    return walk(cwd, path, 0, node, 0);
}

fs_result_t ramfs_create(uint32_t cwd, const char *path, int directory) {
    uint32_t parent;
    char name[RAMFS_NAME];
    fs_result_t result = walk(cwd, path, 1, &parent, name);
    if (result != FS_OK) return result;
    if (parent >= RAMFS_NODES) return FS_READ_ONLY;
    if (child(parent, name) != RAMFS_VISIBLE_NODES) return FS_EXISTS;
    for (uint32_t i = 1; i < RAMFS_NODES; ++i) {
        if (nodes[i].used) continue;
        nodes[i].parent = parent;
        nodes[i].directory = !!directory;
        nodes[i].size = 0;
        nodes[i].data[0] = '\0';
        uint32_t j = 0;
        do { nodes[i].name[j] = name[j]; } while (name[j++]);
        nodes[i].used = 1;
        return FS_OK;
    }
    return FS_FULL;
}

fs_result_t ramfs_write(uint32_t cwd, const char *path, const char *text, int append) {
    uint32_t index;
    fs_result_t result = ramfs_lookup(cwd, path, &index);
    if (result == FS_NOT_FOUND) {
        result = ramfs_create(cwd, path, 0);
        if (result == FS_OK) result = ramfs_lookup(cwd, path, &index);
    }
    if (result != FS_OK) return result;
    if (index >= RAMFS_NODES) return FS_READ_ONLY;
    if (nodes[index].directory) return FS_IS_DIRECTORY;
    uint32_t pos = append ? nodes[index].size : 0, end = pos;
    while (text[end - pos]) {
        if (end == RAMFS_FILE_SIZE) return FS_TOO_LARGE;
        ++end;
    }
    for (uint32_t i = pos; i < end; ++i) nodes[index].data[i] = text[i - pos];
    nodes[index].data[end] = '\0';
    nodes[index].size = end;
    return FS_OK;
}

fs_result_t ramfs_remove(uint32_t cwd, const char *path) {
    uint32_t index;
    fs_result_t result = ramfs_lookup(cwd, path, &index);
    if (result != FS_OK) return result;
    if (index >= RAMFS_NODES) return FS_READ_ONLY;
    if (nodes[index].directory) return FS_IS_DIRECTORY;
    nodes[index].used = 0;
    return FS_OK;
}

void ramfs_change_directory(uint32_t old_directory, uint32_t new_directory) {
    if (old_directory < RAMFS_NODES && directory_users[old_directory])
        --directory_users[old_directory];
    if (new_directory < RAMFS_NODES) ++directory_users[new_directory];
}

fs_result_t ramfs_rmdir(uint32_t cwd, const char *path) {
    uint32_t index;
    fs_result_t result = ramfs_lookup(cwd, path, &index);
    if (result != FS_OK) return result;
    if (index >= RAMFS_NODES || (program_mounted && index == program_parent)) return FS_READ_ONLY;
    if (!nodes[index].directory) return FS_NOT_DIRECTORY;
    if (index == RAMFS_ROOT || directory_users[index]) return FS_BUSY;
    for (uint32_t i = 1; i < RAMFS_NODES; ++i)
        if (nodes[i].used && nodes[i].parent == index) return FS_NOT_EMPTY;
    nodes[index].used = 0;
    return FS_OK;
}

fs_result_t ramfs_copy(uint32_t cwd, const char *source, const char *destination) {
    uint32_t index;
    fs_result_t result = ramfs_lookup(cwd, source, &index);
    if (result != FS_OK) return result;
    if (index >= RAMFS_NODES) return FS_READ_ONLY;
    if (nodes[index].directory) return FS_IS_DIRECTORY;
    result = ramfs_create(cwd, destination, 0);
    if (result != FS_OK) return result;
    return ramfs_write(cwd, destination, nodes[index].data, 0);
}

fs_result_t ramfs_move(uint32_t cwd, const char *source, const char *destination) {
    uint32_t index, parent;
    char name[RAMFS_NAME];
    fs_result_t result = ramfs_lookup(cwd, source, &index);
    if (result != FS_OK) return result;
    if (index == RAMFS_ROOT) return FS_BUSY;
    if (index >= RAMFS_NODES || (program_mounted && index == program_parent)) return FS_READ_ONLY;
    result = walk(cwd, destination, 1, &parent, name);
    if (result != FS_OK) return result;
    if (parent >= RAMFS_NODES) return FS_READ_ONLY;
    uint32_t existing = child(parent, name);
    if (existing == index) return FS_OK;
    if (existing != RAMFS_VISIBLE_NODES) return FS_EXISTS;
    for (uint32_t ancestor = parent;; ancestor = nodes[ancestor].parent) {
        if (ancestor == index) return FS_BAD_PATH;
        if (ancestor == RAMFS_ROOT) break;
    }
    nodes[index].parent = parent;
    uint32_t i = 0;
    do { nodes[index].name[i] = name[i]; } while (name[i++]);
    return FS_OK;
}

void ramfs_init(void) {
    program_mounted = 0;
    for (uint32_t i = 0; i < RAMFS_NODES; ++i) {
        nodes[i].used = 0;
        directory_users[i] = 0;
    }
    nodes[0].used = nodes[0].directory = 1;
    nodes[0].parent = nodes[0].size = 0;
    nodes[0].name[0] = nodes[0].data[0] = '\0';
    ramfs_create(0, "/home", 1);
    ramfs_create(0, "/tmp", 1);
}

const char *ramfs_error(fs_result_t result) {
    static const char *const errors[] = {
        "OK", "Not found", "Not a directory", "Already exists", "Filesystem full",
        "Invalid path", "Is a directory", "File too large", "Directory not empty", "Directory in use",
        "Read-only program filesystem"
    };
    return (unsigned int)result < sizeof(errors) / sizeof(errors[0]) ? errors[result] : "Unknown error";
}

static void put32(uint8_t *p, uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i) p[i] = (uint8_t)(value >> (8 * i));
}
static uint32_t get32(const uint8_t *p) {
    uint32_t value = 0;
    for (unsigned int i = 0; i < 4; ++i) value |= (uint32_t)p[i] << (8 * i);
    return value;
}

void ramfs_export(uint8_t *image) {
    for (uint32_t i = 0; i < RAMFS_NODES; ++i) {
        const fs_node_t *node = &nodes[i];
        *image++ = (uint8_t)node->used;
        *image++ = node->used ? (uint8_t)node->directory : 0;
        put32(image, node->used ? node->parent : 0); image += 4;
        put32(image, node->used ? node->size : 0); image += 4;
        for (uint32_t j = 0; j < RAMFS_NAME; ++j)
            *image++ = node->used ? (uint8_t)node->name[j] : 0;
        for (uint32_t j = 0; j < RAMFS_FILE_SIZE; ++j)
            *image++ = node->used && j < node->size ? (uint8_t)node->data[j] : 0;
    }
}

int ramfs_import(const uint8_t *image) {
    for (uint32_t i = 0; i < RAMFS_NODES; ++i) {
        fs_node_t *node = &staging[i];
        node->used = *image++;
        node->directory = *image++;
        node->parent = get32(image); image += 4;
        node->size = get32(image); image += 4;
        if (node->used > 1 || node->directory > 1 || node->size > RAMFS_FILE_SIZE ||
            (node->directory && node->size)) return 0;
        for (uint32_t j = 0; j < RAMFS_NAME; ++j) node->name[j] = (char)*image++;
        if (node->name[RAMFS_NAME - 1]) return 0;
        for (uint32_t j = 0; j < RAMFS_FILE_SIZE; ++j) node->data[j] = (char)*image++;
        node->data[RAMFS_FILE_SIZE] = 0;
        node->data[node->size] = 0;
    }
    if (!staging[0].used || !staging[0].directory || staging[0].parent != 0) return 0;
    for (uint32_t i = 1; i < RAMFS_NODES; ++i) {
        if (!staging[i].used) continue;
        if (!staging[i].name[0] || same_name(staging[i].name, ".") ||
            same_name(staging[i].name, "..")) return 0;
        for (uint32_t j = 0; staging[i].name[j]; ++j)
            if (staging[i].name[j] == '/') return 0;
        uint32_t parent = staging[i].parent;
        for (uint32_t depth = 0; parent != 0; ++depth) {
            if (depth >= RAMFS_NODES || parent >= RAMFS_NODES ||
                !staging[parent].used || !staging[parent].directory) return 0;
            parent = staging[parent].parent;
        }
        for (uint32_t j = 1; j < i; ++j)
            if (staging[j].used && staging[j].parent == staging[i].parent &&
                same_name(staging[j].name, staging[i].name)) return 0;
    }
    for (uint32_t i = 0; i < RAMFS_NODES; ++i) {
        nodes[i] = staging[i];
        directory_users[i] = 0;
    }
    return 1;
}
