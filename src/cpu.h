#pragma once

#include "process.h"
#include "memory.h"


struct task {
    struct process *proc;
    int duration;
};

struct cpu {
    int clock;
};

enum interrupt_type {
    CPU_INTR_NONE,
    CPU_INTR_PARRIVED,
    CPU_INTR_PEXIT,
    CPU_INTR_ALLOC,
};

struct interrupt {
    enum interrupt_type type;
    void *data0;
    void *data1;
    void *data2;
};

struct interrupt cpu_execute(struct cpu *cpu, struct processes *procs,
                             struct memory *mem, struct task *t);
struct interrupt cpu_idle(struct cpu *cpu, struct processes *procs);
void interrupt_handler(struct interrupt *intr);
