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

    FILE *disk = fopen(fs->disk_path, "r+b");
    if (!disk) return 0;
    for (int j = 0; j < needed; j++) {
        char buffer[FS_BLOCK_SIZE] = {0};
        int offset = j * FS_BLOCK_SIZE;
        int chunk = len - offset;
        if (chunk > FS_BLOCK_SIZE) chunk = FS_BLOCK_SIZE;
        memcpy(buffer, data + offset, (size_t)chunk);
        if (fseek(disk, data_offset(inode->blocks[j]), SEEK_SET) != 0 ||
            fwrite(buffer, 1, sizeof(buffer), disk) != sizeof(buffer)) {
            fclose(disk);
            return 0;
        }
    }
    fclose(disk);
    inode->size = len;
    return save_inodes(fs);
}

int fs_read(struct mini_fs *fs, const char *name, char *out, int out_size) {
    int index = find_inode(fs, name);
    if (index < 0 || !out || out_size <= 0) return 0;
    struct fs_inode *inode = &fs->inodes[index];
    if (inode->size + 1 > out_size) return 0;

    FILE *disk = fopen(fs->disk_path, "rb");
    if (!disk) return 0;
    int copied = 0;
    for (int j = 0; j < FS_BLOCKS_PER_FILE && copied < inode->size; j++) {
        char buffer[FS_BLOCK_SIZE];
        if (inode->blocks[j] < 0) break;
        if (fseek(disk, data_offset(inode->blocks[j]), SEEK_SET) != 0 ||
            fread(buffer, 1, sizeof(buffer), disk) != sizeof(buffer)) {
            fclose(disk);
            return 0;
        }
        int chunk = inode->size - copied;
        if (chunk > FS_BLOCK_SIZE) chunk = FS_BLOCK_SIZE;
        memcpy(out + copied, buffer, (size_t)chunk);
        copied += chunk;
    }
    fclose(disk);
    out[copied] = '\0';
    return copied == inode->size;
}

int fs_delete(struct mini_fs *fs, const char *name) {
    int index = find_inode(fs, name);
    if (index < 0) return 0;
    memset(&fs->inodes[index], 0, sizeof(fs->inodes[index]));
    return save_inodes(fs);
}

void fs_list(struct mini_fs *fs) {
    printf("\nInodes / files:\n");
    for (int i = 0; i < FS_MAX_FILES; i++) {
        struct fs_inode *inode = &fs->inodes[i];
        if (!inode->used) continue;
        printf("inode %d | %-20s | %d bytes | blocks:", i, inode->name, inode->size);
        for (int j = 0; j < FS_BLOCKS_PER_FILE; j++)
            if (inode->blocks[j] >= 0) printf(" %d", inode->blocks[j]);
        printf("\n");
    }
}

void fs_demo_menu(void) {
    struct mini_fs fs;
    if (!fs_init(&fs, "filesystem.disk")) {
        printf("Could not open filesystem.disk\n");
        return;
    }

    char name[FS_NAME_SIZE], data[FS_BLOCK_SIZE * FS_BLOCKS_PER_FILE + 1];
    char output[FS_BLOCK_SIZE * FS_BLOCKS_PER_FILE + 1];
    int choice = -1;
    while (choice != 0) {
        printf("\n=== Mini File System (Inodes) ===\n");
        printf("Disk: filesystem.disk (%d blocks of %d bytes)\n",
               FS_BLOCK_COUNT, FS_BLOCK_SIZE);
        printf("1) Create file  2) Write  3) Read  4) List  5) Delete  0) Back\n> ");
        if (scanf("%d", &choice) != 1) { int c; while ((c = getchar()) != '\n' && c != EOF) {} choice = -1; continue; }
        if (choice == 1) {
            printf("Name: "); scanf("%23s", name);
            printf("%s\n", fs_create(&fs, name) ? "File created (inode allocated)." : "Could not create file.");
        } else if (choice == 2) {
            printf("Name: "); scanf("%23s", name);
            printf("Content (no spaces): "); scanf("%256s", data);
            printf("%s\n", fs_write(&fs, name, data) ? "Data written to disk." : "Could not write data.");
        } else if (choice == 3) {
            printf("Name: "); scanf("%23s", name);
            if (fs_read(&fs, name, output, sizeof(output))) printf("Content: %s\n", output);
            else printf("Could not read file (missing file or buffer too small).\n");
        } else if (choice == 4) {
            fs_list(&fs);
        } else if (choice == 5) {
            printf("Name: "); scanf("%23s", name);
            printf("%s\n", fs_delete(&fs, name) ? "File deleted; inode released." : "File not found.");
        }
    }
}
