#include "process.h"
#include "memory.h"

#include <stdlib.h>

const char *const process_state_strings[] = {
    "NOSTATE", "ARRIVED", "WAITING", "RUNNING", "ALLOCED", "ACCESSED", "FINISHED", "KILLED",
};

void process_queue_add(struct processes *procs, struct process *addend) {
    procs->queue_len++;
    procs->queue[procs->queue_len - 1] = addend;
}

void process_queue_shl(struct processes *procs) {
    for (int i = 0; i < procs->queue_len - 1; i++) {
        procs->queue[i] = procs->queue[i + 1];
    }
    procs->queue_len--;
}

void process_queue_rol(struct processes *procs) {
    struct process *first_proc = procs->queue[0];
    process_queue_shl(procs);
    process_queue_add(procs, first_proc);
}

bool process_are_all_finished(struct processes *procs) {
    bool all_finished = true;
    for (int i = 0; i < procs->list_len; i++) {
        if (procs->list[i].state != PROC_FINISHED &&
            procs->list[i].state != PROC_KILLED) {
            all_finished = false;
            break;
        }
    }
    return all_finished;
}

void process_fill_random(struct processes *procs, int nproc) {
    procs->list_len = nproc;
    procs->queue_len = 0;
    for (int i = 0; i < procs->list_len; i++) {
        procs->queue[i] = NULL;
        procs->list[i].pid = i;
        procs->list[i].priority = rand() % 20 + 1;
        procs->list[i].arrival_time = rand() % 10;
        procs->list[i].execution_time = rand() % 10 + 1;
        procs->list[i].allocation_time = rand() % procs->list[i].execution_time;
        procs->list[i].allocation_address = rand() % VIRTUAL_SIZE;
        procs->list[i].memory_access_time = rand() % (procs->list[i].execution_time - procs->list[i].allocation_time) + procs->list[i].allocation_time;
        procs->list[i].state = PROC_NOSTATE;
    }
}
