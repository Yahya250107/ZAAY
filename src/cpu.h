#pragma once

#include <stdint.h>

#include "scheduler.h"

struct cpu_private;

enum interrupt_type { CPU_INTR_NONE, CPU_INTR_PEXIT, CPU_INTR_SYSCALL };

struct interrupt_ctx {
    enum interrupt_type type;
    union {
        struct {
            uint16_t scn;
            uint16_t arg;
        } syscall;
        uint32_t raw;
    } data;
};

struct cpu_regs {
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
};

struct cpu {
    struct cpu_regs regs;
    uint64_t clk;
    struct cpu_private *_private;
};

#define SCN_EXIT 1
#define SCN_PUTC 42
#define SCN_GETC 67

void cpu_init(struct cpu *cpu);
void cpu_destroy(struct cpu *cpu);

struct interrupt_ctx cpu_syscall(uint16_t scn, uint16_t arg);

void cpu_mem_read(struct cpu *cpu, uint32_t va, uint32_t *out);
void cpu_mem_write(struct cpu *cpu, uint32_t va, uint32_t data);

struct interrupt_ctx cpu_execute(struct cpu *cpu, struct task *task);
