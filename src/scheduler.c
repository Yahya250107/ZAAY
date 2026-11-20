
#include <stddef.h>

#include "scheduler.h"
#include "kernel.h"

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

struct task sched_fetch_next_task(struct scheduler *sched, struct process *procs, uint32_t nproc) {
  (void)sched;
  return sched_fcfs(procs, nproc);
}

void sched_init(struct scheduler* sched, enum scheduler_algorithm algo) {
  sched->algorithm = algo;
}