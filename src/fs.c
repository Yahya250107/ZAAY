#include "fs.h"

#include <stdio.h>

#include <string.h>

static const char fs_magic[8] = {'Z','A','A','Y','F','S','1','\0'};

static long data_offset(int block) {
    return (long)sizeof(fs_magic) + (long)sizeof(struct fs_inode) * FS_MAX_FILES
           + (long)block * FS_BLOCK_SIZE;
}

static int save_inodes(struct mini_fs *fs) {
    FILE *disk = fopen(fs->disk_path, "r+b");
    if (!disk) return 0;
    int ok = fwrite(fs_magic, 1, sizeof(fs_magic), disk) == sizeof(fs_magic) &&
             fwrite(fs->inodes, sizeof(fs->inodes), 1, disk) == 1;
    fclose(disk);
    return ok;
}

static int find_inode(struct mini_fs *fs, const char *name) {
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (fs->inodes[i].used && strcmp(fs->inodes[i].name, name) == 0)
            return i;
    return -1;
}

static int block_is_used(struct mini_fs *fs, int block) {
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (!fs->inodes[i].used) continue;
        for (int j = 0; j < FS_BLOCKS_PER_FILE; j++)
            if (fs->inodes[i].blocks[j] == block) return 1;
    }
    return 0;
}

int fs_init(struct mini_fs *fs, const char *disk_path) {
    memset(fs, 0, sizeof(*fs));
    snprintf(fs->disk_path, sizeof(fs->disk_path), "%s", disk_path);

    FILE *disk = fopen(disk_path, "rb");
    if (disk) {
        char magic[sizeof(fs_magic)];
        int valid = fread(magic, 1, sizeof(magic), disk) == sizeof(magic) &&
                    memcmp(magic, fs_magic, sizeof(magic)) == 0 &&
                    fread(fs->inodes, sizeof(fs->inodes), 1, disk) == 1;
        fclose(disk);
        if (valid) return 1;
    }

    memset(fs->inodes, 0, sizeof(fs->inodes));
    disk = fopen(disk_path, "wb");
    if (!disk) return 0;
    char zero[FS_BLOCK_SIZE] = {0};
    int ok = fwrite(fs_magic, 1, sizeof(fs_magic), disk) == sizeof(fs_magic) &&
             fwrite(fs->inodes, sizeof(fs->inodes), 1, disk) == 1;
    for (int i = 0; ok && i < FS_BLOCK_COUNT; i++)
        ok = fwrite(zero, 1, sizeof(zero), disk) == sizeof(zero);
    fclose(disk);
    return ok;
}

int fs_create(struct mini_fs *fs, const char *name) {
    if (!name || !*name || strlen(name) >= FS_NAME_SIZE ||
        find_inode(fs, name) >= 0) return 0;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (!fs->inodes[i].used) {
            fs->inodes[i].used = 1;
            snprintf(fs->inodes[i].name, FS_NAME_SIZE, "%s", name);
            for (int j = 0; j < FS_BLOCKS_PER_FILE; j++)
                fs->inodes[i].blocks[j] = -1;
            return save_inodes(fs);
        }
    }
    return 0;
}

int fs_write(struct mini_fs *fs, const char *name, const char *data) {
    int index = find_inode(fs, name);
    if (index < 0 || !data) return 0;

    struct fs_inode *inode = &fs->inodes[index];
    int len = (int)strlen(data);
    int needed = (len + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE;
    if (needed > FS_BLOCKS_PER_FILE) return 0;

    for (int j = 0; j < FS_BLOCKS_PER_FILE; j++) inode->blocks[j] = -1;
    for (int j = 0; j < needed; j++) {
        int block;
        for (block = 0; block < FS_BLOCK_COUNT; block++)
            if (!block_is_used(fs, block)) break;
        if (block == FS_BLOCK_COUNT) return 0;
        inode->blocks[j] = block;
    }
