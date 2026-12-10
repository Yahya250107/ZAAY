#pragma once

#include "process.h"
#include <stdbool.h>

enum scheduler_algorithm {
    SCHED_ALG_SJF,
    SCHED_ALG_FCFS,
    SCHED_ALG_PRIORITY,
    SCHED_ALG_ROUND_ROBIN,
};

struct task sched_fcfs(struct processes *procs);
struct task sched_sjf(struct processes *procs);
struct task sched_priority(struct processes *procs);
struct task sched_round_robin(struct processes *procs);
bool sched_alg_is_interruptable(enum scheduler_algorithm alg);
