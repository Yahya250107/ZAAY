#include <stdint.h>
#include <stdio.h>

#include "kernel.h"
#include "scheduler.h"
#include "user.h"

#define MAX_NUM_PROCS 5u
#define PROC_PAGES 1u
#define Q 4

int main(void) {
    struct cpu cpu = {0};
    struct process procs[MAX_NUM_PROCS] = {0};
    struct scheduler sched;

    cpu_init(&cpu);
    sched_init(&sched, SCHED_ALG_FCFS);

    if (cpu._private == NULL) {
        printf("could not initialize cpu\n");
        return 1;
    }

    for (uint32_t i = 0; i < MAX_NUM_PROCS; i++) {
        if (!create_process(&cpu, &procs[i], i, i, 20, tasks_greet_user,
                            PROC_PAGES)) {
            printf("could not create process P%u\n", i);
            cpu_destroy(&cpu);
            return 1;
        }

        printf("created process P%u\n", procs[i].pid);
    }

    while (1) {
        struct task task = sched_fetch_next_task(
            &sched, procs, sizeof(procs) / sizeof(procs[0]));

        struct interrupt_ctx in;

        if (task.proc == NULL)
            break;

        in = cpu_execute(&cpu, &task);

        switch (in.type) {
        case CPU_INTR_SYSCALL:
            syscall_handler(&cpu, task.proc, in);
            break;

        case CPU_INTR_PEXIT:
            task.proc->state = PROC_FINISHED;

            printf("process P%u exited\n", task.proc->pid);
            break;
        case CPU_INTR_NONE:
            break;
        }
    }

    printf("cpu cycles: %llu\n", (unsigned long long)cpu.clk);

    cpu_destroy(&cpu);

    return 0;
}
