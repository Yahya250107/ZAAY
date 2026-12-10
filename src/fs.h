#pragma once

#define FS_MAX_FILES 8
#define FS_BLOCK_COUNT 32
#define FS_BLOCK_SIZE 64
#define FS_NAME_SIZE 24
#define FS_BLOCKS_PER_FILE 4

struct fs_inode {
    int used;
    char name[FS_NAME_SIZE];
    int size;
    int blocks[FS_BLOCKS_PER_FILE];
};

struct mini_fs {
    struct fs_inode inodes[FS_MAX_FILES];
    char disk_path[128];
};

int fs_init(struct mini_fs *fs, const char *disk_path);
int fs_create(struct mini_fs *fs, const char *name);
int fs_write(struct mini_fs *fs, const char *name, const char *data);
int fs_read(struct mini_fs *fs, const char *name, char *out, int out_size);
void fs_list(struct mini_fs *fs);
int fs_delete(struct mini_fs *fs, const char *name);
void fs_demo_menu(void);
