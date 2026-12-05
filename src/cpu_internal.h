#pragma once

#include <stdint.h>

#include "kernel.h"

#define PTE_VALID (1u << 0)
#define PTE_READ (1u << 1)
#define PTE_WRITE (1u << 2)
#define PTE_EXEC (1u << 3)
#define PTE_CACHE (1u << 4)

#define PTE_PFN_SHIFT 8u
#define PTE_PFN_MASK (0xffu << PTE_PFN_SHIFT)

struct tlb_entry {
    bool valid;
    uint32_t tag;
    uint32_t vpn;
    uint32_t pte;
};

struct cpu_private {
    uint8_t ram[CPU_RAM_SIZE];

    bool page_used[CPU_PAGE_COUNT];

    struct process *proc;

    struct tlb_entry tlb[MAX_TLB];
    uint32_t tlb_next;
};

bool cpu_alloc_pages(struct cpu *cpu, uint32_t page_count, uint32_t *pfn);

bool cpu_phys_read(struct cpu *cpu, uint32_t pa, void *data, uint32_t size);

bool cpu_phys_write(struct cpu *cpu, uint32_t pa, const void *data,
                    uint32_t size);

void cpu_tlb_flush(struct cpu *cpu, uint32_t pid);
