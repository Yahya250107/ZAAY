#include <stdlib.h>
#include <string.h>

#include "cpu_internal.h"

bool cpu_alloc_pages(struct cpu *cpu, uint32_t page_count, uint32_t *pfn) {
    struct cpu_private *priv = cpu->_private;

    if (page_count == 0 || page_count > CPU_PAGE_COUNT)
        return false;

    for (uint32_t i = 0; i <= CPU_PAGE_COUNT - page_count; i++) {
        uint32_t j;

        for (j = 0; j < page_count; j++) {
            if (priv->page_used[i + j])
                break;
        }

        if (j != page_count)
            continue;

        for (j = 0; j < page_count; j++)
            priv->page_used[i + j] = true;

        *pfn = i;
        return true;
    }

    return false;
}

bool cpu_phys_read(struct cpu *cpu, uint32_t pa, void *data, uint32_t size) {
    struct cpu_private *priv = cpu->_private;

    if (pa > CPU_RAM_SIZE || size > CPU_RAM_SIZE - pa)
        return false;

    memcpy(data, &priv->ram[pa], size);
    return true;
}

bool cpu_phys_write(struct cpu *cpu, uint32_t pa, const void *data,
                    uint32_t size) {
    struct cpu_private *priv = cpu->_private;

    if (pa > CPU_RAM_SIZE || size > CPU_RAM_SIZE - pa)
        return false;

    memcpy(&priv->ram[pa], data, size);
    return true;
}

void cpu_tlb_flush(struct cpu *cpu, uint32_t pid) {
    struct cpu_private *priv = cpu->_private;

    for (uint32_t i = 0; i < MAX_TLB; i++) {
        if (priv->tlb[i].valid && priv->tlb[i].tag == pid)
            priv->tlb[i].valid = false;
    }
}

static bool cpu_xlat(struct cpu *cpu, uint32_t va, bool write, uint32_t *pa) {
    struct cpu_private *priv = cpu->_private;
    struct process *proc = priv->proc;

    uint32_t vpn = va / CPU_PAGE_SIZE;
    uint32_t offset = va % CPU_PAGE_SIZE;
    uint32_t pte = 0;
    uint32_t pte_pa;

    if (proc == NULL || va >= CPU_RAM_SIZE) {
        return false;
    }

    // tlb lookup
    for (uint32_t i = 0; i < MAX_TLB; i++) {
        if (priv->tlb[i].valid && priv->tlb[i].tag == proc->pid &&
            priv->tlb[i].vpn == vpn) {

            pte = priv->tlb[i].pte;
            goto check_pte;
        }
    }

    // miss :(
    pte_pa = proc->pt_root + vpn * sizeof(uint32_t);

    if (!cpu_phys_read(cpu, pte_pa, &pte, sizeof(pte))) {
        return false;
    }

    if (!(pte & PTE_VALID)) {
        return false;
    }

    // cache
    priv->tlb[priv->tlb_next].valid = true;
    priv->tlb[priv->tlb_next].tag = proc->pid;
    priv->tlb[priv->tlb_next].vpn = vpn;
    priv->tlb[priv->tlb_next].pte = pte;
    priv->tlb_next = (priv->tlb_next + 1) % MAX_TLB;

check_pte:

    if (!(pte & PTE_VALID) || (write && !(pte & PTE_WRITE)) ||
        (!write && !(pte & PTE_READ))) {

        return false;
    }

    uint32_t pfn = (pte & PTE_PFN_MASK) >> PTE_PFN_SHIFT;

    *pa = pfn * CPU_PAGE_SIZE + offset;

    if (*pa >= CPU_RAM_SIZE) {
        return false;
    }

    return true;
}

void cpu_init(struct cpu *cpu) {
    cpu->_private = calloc(1, sizeof(struct cpu_private));

    memset(&cpu->regs, 0, sizeof(cpu->regs));
    cpu->clk = 0;
}

void cpu_destroy(struct cpu *cpu) {
    free(cpu->_private);
    cpu->_private = NULL;
}

void cpu_mem_read(struct cpu *cpu, uint32_t va, uint32_t *out) {
    struct cpu_private *priv = cpu->_private;

    for (uint32_t i = 0; i < sizeof(*out); i++) {
        uint32_t pa;
        if (!cpu_xlat(cpu, va + i, false, &pa))
            return;

        *out |= (uint32_t)priv->ram[pa] << (i * 8);
    }
}

void cpu_mem_write(struct cpu *cpu, uint32_t va, uint32_t data) {
    struct cpu_private *priv = cpu->_private;

    for (uint32_t i = 0; i < sizeof(data); i++) {
        uint32_t pa;
        if (!cpu_xlat(cpu, va + i, true, &pa))
            return;

        priv->ram[pa] = (uint8_t)(data >> (i * 8));
    }
}

struct interrupt_ctx cpu_syscall(uint16_t scn, uint16_t arg) {
    struct interrupt_ctx in;
    in.type = CPU_INTR_SYSCALL;
    in.data.syscall.scn = scn;
    in.data.syscall.arg = arg;

    return in;
}

struct interrupt_ctx cpu_execute(struct cpu *cpu, struct task *task) {
    struct cpu_private *priv = cpu->_private;

    struct interrupt_ctx in = {CPU_INTR_NONE};

    if (task->proc == NULL || task->proc->state == PROC_FINISHED)
        return in;

    priv->proc = task->proc;

    cpu->regs = task->proc->saved_regs;

    while (task->cpu_time > 0 && task->proc->execution_time > 0) {

        in = task->proc->code(cpu);

        task->proc->saved_regs = cpu->regs;

        task->cpu_time--;
        task->proc->execution_time--;

        cpu->clk++;

        if (in.type != CPU_INTR_NONE) {
            return in;
        }
    }

    if (task->proc->execution_time == 0)
        in.type = CPU_INTR_PEXIT;

    return in;
}
