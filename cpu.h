#pragma once

#include "process.h"

enum interrupt_type {
    CPU_INTR_NONE,
    CPU_INTR_PEXIT,
};

struct interrupt {
    enum interrupt_type type;
    void *data;
};

struct task {
    struct process *proc;
    int cpu_time;
};

struct cpu {
    int cycle_count;
};

struct interrupt cpu_execute(struct cpu *cpu, struct task *task);
