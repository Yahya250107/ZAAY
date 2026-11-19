#include <stddef.h>

#include "cpu.h"
#include "process.h"
#include "scheduler.h"

struct task sched_fcfs(struct process *procs, int nproc) {
    struct task t;
    t.proc = NULL;
    t.cpu_time = 0;
    
    for (int i = 0; i < nproc; i++){
        if (procs[i].state == PROC_FINISHED) continue;
        t.proc = &procs[i];
        t.cpu_time = procs[i].execution_time;
        break;
    }
    
    return t;
}
