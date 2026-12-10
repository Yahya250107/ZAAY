#include "scheduler.h"
#include "cpu.h"

#include <stdbool.h>
#include <stddef.h>


struct task sched_fcfs(struct processes *procs) {
    struct task t = {.proc = NULL, .duration = 0};

    if (procs->queue_len > 0) {
        t.proc = procs->queue[0];
        t.duration = procs->queue[0]->execution_time;
    }

    return t;
}

struct task sched_sjf(struct processes *procs) {
    struct task t = {.proc = NULL, .duration = 0};

    int starting_index = -1;
    for (int i = 0; i < procs->list_len; i++) {
        if (procs->list[i].state != PROC_NOSTATE &&
            procs->list[i].state != PROC_FINISHED &&
            procs->list[i].state != PROC_KILLED) {
            starting_index = i;
            break;
        }
    }
    if (starting_index == -1)
        return t;

    int best_index = starting_index;
    for (int i = starting_index; i < procs->list_len; i++) {
        if (procs->list[i].state != PROC_NOSTATE &&
            procs->list[i].state != PROC_FINISHED &&
            procs->list[i].state != PROC_KILLED &&
            procs->list[i].execution_time < procs->list[best_index].execution_time) {
            best_index = i;
        }
    }
    t.proc = &procs->list[best_index];
    t.duration = procs->list[best_index].execution_time;

    return t;
}

struct task sched_priority(struct processes *procs) {
    struct task t = {.proc = NULL, .duration = 0};

    int starting_index = -1;
    for (int i = 0; i < procs->list_len; i++) {
        if (procs->list[i].state != PROC_NOSTATE &&
            procs->list[i].state != PROC_FINISHED &&
            procs->list[i].state != PROC_KILLED) {
            starting_index = i;
            break;
        }
    }
    if (starting_index == -1)
        return t;

    int best_index = starting_index;
    for (int i = starting_index; i < procs->list_len; i++) {
        if (procs->list[i].state != PROC_NOSTATE &&
            procs->list[i].state != PROC_FINISHED &&
            procs->list[i].state != PROC_KILLED &&
            procs->list[i].priority > procs->list[best_index].priority) {
            best_index = i;
        }
    }
    t.proc = &procs->list[best_index];
    t.duration = procs->list[best_index].execution_time;

    return t;
}

struct task sched_round_robin(struct processes *procs) {
    struct task t = {.proc = NULL, .duration = 0};

    if (procs->queue_len > 0) {
        t.proc = procs->queue[0];
        t.duration = QUANTUM;
    }

    return t;
}

bool sched_alg_is_interruptable(enum scheduler_algorithm alg) {
    return alg == SCHED_ALG_SJF || alg == SCHED_ALG_PRIORITY;
}
