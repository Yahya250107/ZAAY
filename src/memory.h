#pragma once

#include <stdbool.h>

#define VIRTUAL_SIZE 16
#define PHYSICAL_SIZE 32
#define MAX_NUM_PAGES 4
#define MAX_NUM_FRAMES 8
#define MAX_NUM_TLB_ENTRIES 2
#define NUM_RESIDENT_FRAMES 3 // fewer than pages, so replacement happens
#define TLB_TIME_NS 10.0
#define MEM_TIME_NS 100.0
#define FAULT_TIME_NS 8000000.0 // 8 ms

struct pte {
    int frame; // -1 = not in RAM
    bool used;
    int stamp; // load time (FIFO) or last access time (LRU)
};

struct tlb_entry {
    int page;
    int frame;
};

struct memory {
    struct pte page_table[MAX_NUM_PAGES];
    struct tlb_entry tlb[MAX_NUM_TLB_ENTRIES];
    int page_table_len;
    bool lru; // false = FIFO
    int resident, time, tlb_next;
    int accesses, hits, faults;
};

int memory_translate(struct memory *mem, int logical);
void memory_access(struct memory *mem, int logical);
bool memory_allocate(struct memory *mem, int logical);
void memory_free(struct memory *mem, int logical);
void memory_fill_random(struct memory *mem, int page_table_len);
bool memory_is_frame_mapped(struct memory *mem, int frame);
void memory_optimal_demo(void);
