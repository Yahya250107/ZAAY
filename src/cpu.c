#include "cpu.h"

#include <stddef.h>

struct interrupt cpu_execute(struct cpu *cpu, struct processes *procs,
                             struct memory *mem, struct task *t) {
    struct interrupt intr = {
        .type = CPU_INTR_NONE, .data0 = NULL, .data1 = NULL, .data2 = NULL};

    while (true) {
        if (t->proc->execution_time == 0) {
            t->proc->execution_time = -1;
            intr.type = CPU_INTR_PEXIT;
            intr.data0 = (void *)procs;
            intr.data1 = (void *)mem;
            intr.data2 = (void *)t->proc;
            return intr;
        }

        if (t->duration == 0) {
            t->duration = -1;
            intr.type = CPU_INTR_NONE;
            intr.data0 = (void *)procs;
            intr.data1 = (void *)t->proc;
            return intr;
        }

        for (int i = 0; i < procs->list_len; i++) {
            if (procs->list[i].arrival_time == 0) {
                procs->list[i].arrival_time = -1;
                intr.type = CPU_INTR_PARRIVED;
                intr.data0 = (void *)procs;
                intr.data1 = (void *)&procs->list[i];
                return intr;
            }
        }
        for (int i = 0; i < procs->list_len; i++) {
            if (procs->list[i].arrival_time > 0)
                procs->list[i].arrival_time--;
        }

        if (t->proc->allocation_time == 0) {
            t->proc->allocation_time = -1;
            intr.type = CPU_INTR_ALLOC;
            intr.data0 = (void *)procs;
            intr.data1 = (void *)mem;
            intr.data2 = (void *)t->proc;
            return intr;
        } else if (t->proc->allocation_time > 0) {
            t->proc->allocation_time--;
        }

        if (t->proc->memory_access_time == 0) {
            t->proc->memory_access_time = -1;
            intr.type = CPU_INTR_ACCESS;
            intr.data0 = (void *)mem;
            intr.data1 = (void *)t->proc;
            return intr;
        } else if (t->proc->memory_access_time > 0) {
            t->proc->memory_access_time--;
        }

        cpu->gantt[cpu->clock] = t->proc->pid;
        cpu->clock++;
        t->duration--;
        t->proc->execution_time--;
    }

    return intr;
}

struct interrupt cpu_idle(struct cpu *cpu, struct processes *procs) {
    struct interrupt intr = {
        .type = CPU_INTR_NONE, .data0 = NULL, .data1 = NULL, .data2 = NULL};

    while (true) {
        for (int i = 0; i < procs->list_len; i++) {
            if (procs->list[i].arrival_time == 0) {
                procs->list[i].arrival_time = -1;
                intr.type = CPU_INTR_PARRIVED;
                intr.data0 = (void *)procs;
                intr.data1 = (void *)&procs->list[i];
                return intr;
            }
        }
        for (int i = 0; i < procs->list_len; i++) {
            if (procs->list[i].arrival_time > 0)
                procs->list[i].arrival_time--;
        }

        cpu->gantt[cpu->clock] = -1;
        cpu->clock++;
    }
}

void interrupt_handler(struct interrupt *intr) {
    if (intr->type == CPU_INTR_PEXIT) {
        struct processes *procs = (struct processes *)intr->data0;
        struct memory *mem = (struct memory *)intr->data1;
        struct process *current_proc = (struct process *)intr->data2;

        current_proc->state = PROC_FINISHED;
        memory_free(mem, current_proc->allocation_address);
        process_queue_shl(procs);
    } else if (intr->type == CPU_INTR_PARRIVED) {
        struct processes *procs = (struct processes *)intr->data0;
        struct process *arrived_proc = (struct process *)intr->data1;

        arrived_proc->state = PROC_ARRIVED;
        process_queue_add(procs, arrived_proc);
    } else if (intr->type == CPU_INTR_NONE) {
        struct processes *procs = (struct processes *)intr->data0;
        struct process *current_proc = (struct process *)intr->data1;

        current_proc->state = PROC_WAITING;
        process_queue_rol(procs);
    } else if (intr->type == CPU_INTR_ALLOC) {
        struct memory *mem = (struct memory *)intr->data1;
        struct process *current_proc = (struct process *)intr->data2;

        current_proc->state = PROC_ALLOCED;
        bool success = memory_allocate(mem, current_proc->allocation_address);
        if (!success)
            current_proc->murder = true;
    } else if (intr->type == CPU_INTR_ACCESS) {
        struct memory *mem = (struct memory *)intr->data0;
        struct process *current_proc = (struct process *)intr->data1;

        current_proc->state = PROC_ACCESSED;
        memory_access(mem, current_proc->allocation_address);
    }
}
