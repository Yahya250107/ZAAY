#pragma once

#include <stdbool.h>

#define VIRTUAL_SIZE 16
#define PHYSICAL_SIZE 32
#define MAX_NUM_PAGES 4
#define MAX_NUM_FRAMES 8
#define MAX_NUM_TLB_ENTRIES 4

struct pte {
    int frame;
    bool used;
};

struct tlb_entry {
    int page;
    int frame;
};

struct memory {
    struct pte page_table[MAX_NUM_PAGES];
    struct tlb_entry tlb[MAX_NUM_TLB_ENTRIES];
    int page_table_len;
};

int memory_translate(struct memory *mem, int logical);
bool memory_allocate(struct memory *mem, int logical);
void memory_free(struct memory *mem, int logical);
void memory_fill_random(struct memory *mem, int page_table_len);
bool memory_is_frame_mapped(struct memory *mem, int frame);

