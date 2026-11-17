#pragma once

#include "cpu.h"
#include "process.h"

enum scheduler_algorithm {
    SCHED_ALG_SJF,
    SCHED_ALG_FCFS,
    SCHED_ALG_PRIORITY,
    SCHED_ALG_ROUND_ROBIN,
};

struct scheduler {
    enum scheduler_algorithm algorithm;
};

struct task sched_fetch_next_task(struct scheduler *sched, struct process *procs, int nproc);
struct task sched_sfj(struct process *procs, int nproc);
struct task sched_fcfs(struct process *procs, int nproc);
struct task sched_priority(struct process *procs, int nproc);
struct task sched_round_robin(struct process *procs, int nproc);
