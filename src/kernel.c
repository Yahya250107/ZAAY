#include <stdbool.h>
#include <stdio.h>

#include "cpu_internal.h"

bool create_process(struct cpu *cpu, struct process *proc, uint32_t pid,
                    uint32_t priority, uint32_t execution_time,
                    struct interrupt_ctx (*code)(struct cpu *cpu),
                    uint32_t page_count) {
    uint32_t pfn;
    uint32_t pt_pages = (CPU_PAGE_COUNT * sizeof(uint32_t)) / CPU_PAGE_SIZE;

    if (page_count == 0 || page_count + pt_pages > CPU_PAGE_COUNT)
        return false;

    if (!cpu_alloc_pages(cpu, pt_pages + page_count, &pfn))
        return false;

    proc->pid = pid;
    proc->priority = priority;
    proc->execution_time = execution_time;
    proc->code = code;
    proc->state = PROC_WAITING;
    proc->pt_root = pfn * CPU_PAGE_SIZE;

    cpu_tlb_flush(cpu, pid);

    for (uint32_t vpn = 0; vpn < CPU_PAGE_COUNT; vpn++) {
        uint32_t pte = 0;

        if (vpn < page_count) {
            uint32_t data_pfn = pfn + pt_pages + vpn;

            pte |= PTE_VALID;
            pte |= PTE_READ;
            pte |= PTE_WRITE;
            pte |= PTE_CACHE;
            pte |= data_pfn << PTE_PFN_SHIFT;
        }

        uint32_t pte_pa = proc->pt_root + vpn * sizeof(uint32_t);

        if (!cpu_phys_write(cpu, pte_pa, &pte, sizeof(pte)))
            return false;
    }

    return true;
}

void syscall_handler(struct cpu *cpu, struct process *proc,
                     struct interrupt_ctx in) {
    switch (in.data.syscall.scn) {
    case SCN_EXIT:
        proc->state = PROC_FINISHED;
        printf("\nprocess finished P%u\n", proc->pid);
        break;

    case SCN_PUTC:
        putchar((char)(uint8_t)in.data.syscall.arg);
        fflush(stdout);
        break;

    case SCN_GETC: {
        int ch = getchar();

        cpu->regs.r0 = (ch == EOF) ? UINT32_MAX : (uint32_t)(uint8_t)ch;

        break;
    }

    default:
        printf("\nP%u: invalid syscall %u\n", proc->pid, in.data.syscall.scn);

        proc->state = PROC_FINISHED;
        break;
    }

    proc->saved_regs = cpu->regs;
}
