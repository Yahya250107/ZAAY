#include "memory.h"

#include <stdlib.h>

int memory_translate(struct memory *mem, int logical) {
    int pagesz = VIRTUAL_SIZE / mem->page_table_len;
    int page = logical / pagesz;
    int offset = logical % pagesz;
    int frame = mem->page_table[page].frame;
    // add tlb thing somewhere here i think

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
        int frame = rand() % (page_table_len * 2);
        while (memory_is_frame_mapped(mem, frame)) {
            frame = rand() % (page_table_len * 2);
        }
        mem->page_table[i].frame = frame;
        mem->page_table[i].used = false;
    }
}
