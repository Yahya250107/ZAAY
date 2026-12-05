#include <stddef.h>

#include "kernel.h"
#include "scheduler.h"

struct task sched_fcfs(struct process *procs, uint32_t nproc) {
    struct task task = {NULL, 0};

    for (uint32_t i = 0; i < nproc; i++) {
        if (procs[i].state == PROC_FINISHED)
            continue;

        task.proc = &procs[i];
        task.cpu_time = 1;

        procs[i].state = PROC_RUNNING;

        break;
    }

    return task;
}
struct task sched_sjf(struct process *procs, uint32_t nproc) {
    struct task task = {NULL, 0};
    int starting_index = -1;
    for (uint32_t i = 0; i < nproc; i++) {
        if (procs[i].execution_time != 0) {
            starting_index = i;
            break;
        }
    }
    if (starting_index == -1)
        return task;
    int shortest_index = starting_index;
    for (uint32_t i = 0; i < nproc; i++) {
        if (procs[i].execution_time == 0)
            continue;
        if (procs[i].execution_time < procs[shortest_index].execution_time) {
            shortest_index = i;
        }
    }
    task.proc = &procs[shortest_index];
    task.cpu_time = 1;
    procs[shortest_index].state = PROC_RUNNING;
    return task;
}
struct task sched_priority(struct process *procs, uint32_t nproc) {
    struct task task = {NULL, 0};
    int starting_index = -1;
    for (uint32_t i = 0; i < nproc; i++) {
        if (procs[i].execution_time != 0) {
            starting_index = i;
            break;
        }
    }
    if (starting_index == -1)
        return task;
    int best_index = starting_index;
    for (uint32_t i = 0; i < nproc; i++) {
        if (procs[i].execution_time == 0)
            continue;
        if (procs[i].priority > procs[best_index].priority) {
            best_index = i;
        }
    }
    task.proc = &procs[best_index];
    task.cpu_time = 1;
    procs[best_index].state = PROC_RUNNING;
    return task;
}
struct task sched_rr(struct process *procs, uint32_t nproc, int Q) {
    static uint32_t next = 0;
    strct task task = {NULL, 0};
    for (uint32_t k = 0; k < nproc; k++) {
        uint32_t i = (next + k) % nproc;
        if (procs[i].state == PROC_FINISHED)
            continue;
        task.proc = &procs[i];
        task.cpu_time = Q;
        procs[i].state = PROC_RUNNING;
        next = (i + 1) % mproc;
        break;
    }
    return task;
}

struct task sched_fetch_next_task(struct scheduler *sched,
                                  struct process *procs, uint32_t nproc) {
    (void)sched;
    return sched_fcfs(procs, nproc);
}

void sched_init(struct scheduler *sched, enum scheduler_algorithm algo) {
    sched->algorithm = algo;
}
