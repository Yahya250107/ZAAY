#include <stdio.h>

#include "cpu.h"
#include "process.h"
#include "scheduler.h"

#define MAX_NUM_PROCS 8

struct system {
    struct cpu cpu;
    struct scheduler sched;
    struct process procs[MAX_NUM_PROCS];
};

int main(void) {
    struct system sys = {0};
    printf("hi lol!\n");
    return 0;
}
