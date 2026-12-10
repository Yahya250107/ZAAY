#include "memory.h"

#include <stdlib.h>
#include <stdio.h>

int memory_translate(struct memory *mem, int logical) {
    int pagesz = VIRTUAL_SIZE / mem->page_table_len;
    int page = logical / pagesz;
    int offset = logical % pagesz;
    int frame = mem->page_table[page].frame;
    // only a lookup (used for printing), TLB is in memory_access()
    if (frame < 0)
        return -1;

    int physical = frame * pagesz + offset;
    return physical;
}

bool memory_allocate(struct memory *mem, int logical) {
    int pagesz = VIRTUAL_SIZE / mem->page_table_len;
    int page = logical / pagesz;
    if (mem->page_table[page].used) {
        return false;
    } else {
        mem->page_table[page].used = true;
        return true;
    }
}

void memory_free(struct memory *mem, int logical) {
    int pagesz = VIRTUAL_SIZE / mem->page_table_len;
    int page = logical / pagesz;
    mem->page_table[page].used = false;
}

bool memory_is_frame_mapped(struct memory *mem, int frame) {
    int mapped = false;
    for (int i = 0; i < mem->page_table_len; i++) {
        if (mem->page_table[i].frame == frame) {
            mapped = true;
            break;
        }
    }
    return mapped;
}

void memory_fill_random(struct memory *mem, int page_table_len) {
    mem->page_table_len = page_table_len;
    for (int i = 0; i < mem->page_table_len; i++) {
        mem->page_table[i].frame = -1; // loaded on first access
        mem->page_table[i].used = false;
    }
    for (int i = 0; i < MAX_NUM_TLB_ENTRIES; i++) {
        mem->tlb[i].page = -1;
        mem->tlb[i].frame = -1;
    }
}

// put a page in RAM, evicting the one with the oldest stamp if RAM is full
static void page_load(struct memory *mem, int page) {
    int frame;
    if (mem->resident < NUM_RESIDENT_FRAMES) {
        do {
            frame = rand() % MAX_NUM_FRAMES;
        } while (memory_is_frame_mapped(mem, frame));
        mem->resident++;
    } else {
        int victim = -1;
        for (int i = 0; i < mem->page_table_len; i++) {
            if (mem->page_table[i].frame >= 0 &&
                (victim < 0 ||
                 mem->page_table[i].stamp < mem->page_table[victim].stamp))
                victim = i;
        }
        frame = mem->page_table[victim].frame;
        mem->page_table[victim].frame = -1;
        for (int i = 0; i < MAX_NUM_TLB_ENTRIES; i++) {
            if (mem->tlb[i].page == victim) {
                mem->tlb[i].page = -1;
                mem->tlb[i].frame = -1;
            }
        }
    }
    mem->page_table[page].frame = frame;
}

void memory_access(struct memory *mem, int logical) {
    int page = logical / (VIRTUAL_SIZE / mem->page_table_len);
    bool hit = false;
    bool fault = mem->page_table[page].frame < 0;
    for (int i = 0; i < MAX_NUM_TLB_ENTRIES; i++) {
        if (mem->tlb[i].page == page)
            hit = true;
    }

    mem->accesses++;
    if (hit) {
        mem->hits++;
    } else {
        if (fault) {
            mem->faults++;
            page_load(mem, page);
        }
        // TLB replacement is FIFO, empty entries are filled first
        int slot = mem->tlb_next;
        for (int i = 0; i < MAX_NUM_TLB_ENTRIES; i++) {
            if (mem->tlb[i].page < 0)
                slot = i;
        }
        if (slot == mem->tlb_next)
            mem->tlb_next = (mem->tlb_next + 1) % MAX_NUM_TLB_ENTRIES;
        mem->tlb[slot].page = page;
        mem->tlb[slot].frame = mem->page_table[page].frame;
    }

    // FIFO stamps only on load, LRU on every access
    if (fault || mem->lru)
        mem->page_table[page].stamp = ++mem->time;
}


// Demonstration of Optimal: evict the page whose next use is farthest away.
void memory_optimal_demo(void) {
    const int refs[] = {0, 1, 2, 3, 0, 1, 4, 0, 1, 2, 3, 4};
    const int count = (int)(sizeof(refs) / sizeof(refs[0]));
    int frames[3] = {-1, -1, -1};
    int faults = 0;

    printf("\n=== Optimal page replacement ===\n");
    printf("Reference string: ");
    for (int i = 0; i < count; i++) printf("%d ", refs[i]);
    printf("\n\n");

    for (int i = 0; i < count; i++) {
        int slot = -1;
        for (int j = 0; j < 3; j++) {
            if (frames[j] == refs[i]) {
                slot = j;
                break;
            }
            if (frames[j] == -1 && slot == -1) slot = j;
        }

        bool fault = slot < 0 || frames[slot] != refs[i];
        if (fault) {
            faults++;
            if (slot < 0) {
                int victim = -1, farthest = -1;
                for (int j = 0; j < 3; j++) {
                    int next = count + 1;
                    for (int k = i + 1; k < count; k++) {
                        if (refs[k] == frames[j]) { next = k; break; }
                    }
                    if (next > farthest) { farthest = next; victim = j; }
                }
                slot = victim;
            }
            frames[slot] = refs[i];
        }

        printf("Page %d: %s | frames: ", refs[i], fault ? "FAULT" : "hit  ");
        for (int j = 0; j < 3; j++) {
            if (frames[j] < 0) printf("[ - ] ");
            else printf("[%2d] ", frames[j]);
        }
        printf("\n");
    }
    printf("\nTotal page faults (Optimal): %d / %d\n", faults, count);
}
