#pragma once

#include <stdint.h>

#include <stdbool.h>

#include "cpu.h"

#define CPU_PAGE_SIZE 256u
#define CPU_PAGE_COUNT 256u
#define CPU_RAM_SIZE (CPU_PAGE_SIZE * CPU_PAGE_COUNT)

#define MAX_TLB 10u

enum process_state {
    PROC_WAITING,
    PROC_RUNNING,
    PROC_FINISHED,
};

struct process {
    uint32_t pid;
    uint32_t priority;
    uint32_t execution_time;

    uint32_t pt_root;

    enum process_state state;
    struct cpu_regs saved_regs;

    struct interrupt_ctx (*code)(struct cpu *cpu);
};

struct task {
    struct process *proc;
    uint32_t cpu_time;
};

bool create_process(struct cpu *cpu, struct process *proc, uint32_t pid,
                    uint32_t priority, uint32_t execution_time,
                    struct interrupt_ctx (*code)(struct cpu *),
                    uint32_t page_count);
void syscall_handler(struct cpu *cpu, struct process *proc,
                     struct interrupt_ctx in);
