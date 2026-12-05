#pragma once

#include <stdint.h>

struct process;

enum scheduler_algorithm {
    SCHED_ALG_SJF,
    SCHED_ALG_FCFS,
    SCHED_ALG_PRIORITY,
    SCHED_ALG_ROUND_ROBIN,
};

struct scheduler {
    enum scheduler_algorithm algorithm;
};

struct task sched_fetch_next_task(struct scheduler *sched,
                                  struct process *procs, uint32_t nproc);
struct task sched_fcfs(struct process *procs, uint32_t nproc);
struct task sched_sjf(struct process *procs, uint32_t nproc);
struct task sched_priority(struct process *procs, uint32_t nproc);
struct task sched_rr(struct process *procs, uint32_t nproc);
void sched_init(struct scheduler *sched, enum scheduler_algorithm algo);
