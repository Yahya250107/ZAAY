#pragma once

#include <stdbool.h>

#define QUANTUM 4
#define MAX_NUM_PROCS 8u

extern const char *const process_state_strings[];
enum process_state {
    PROC_NOSTATE = 0,
    PROC_ARRIVED = 1,
    PROC_WAITING = 2,
    PROC_RUNNING = 3,
    PROC_ALLOCED = 4,
    PROC_ACCESSED = 5,
    PROC_FINISHED = 6,
    PROC_KILLED = 7,
};

struct process {
    int pid;
    int priority;
    int arrival_time;
    int execution_time;
    int allocation_time;
    int allocation_address;
    int memory_access_time;
    enum process_state state;
    bool murder;
};

struct processes {
    struct process list[MAX_NUM_PROCS];
    struct process *queue[MAX_NUM_PROCS];
    int list_len;
    int queue_len;
};

void process_fill_random(struct processes *procs, int nproc);
void process_queue_add(struct processes *procs, struct process *addend);
void process_queue_shl(struct processes *procs);
void process_queue_rol(struct processes *procs);
bool process_are_all_finished(struct processes *procs);
