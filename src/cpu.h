#pragma once

#include "memory.h"
#include "process.h"

struct task {
    struct process *proc;
    int duration;
};

#define GANTT_MAX 128 // enough for MAX_NUM_PROCS processes

struct cpu {
    int clock;
    int gantt[GANTT_MAX]; // pid that ran at each tick, -1 = idle
};

enum interrupt_type {
    CPU_INTR_NONE,
    CPU_INTR_PARRIVED,
    CPU_INTR_PEXIT,
    CPU_INTR_ALLOC,
    CPU_INTR_ACCESS,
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
