#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cpu.h"
#include "memory.h"
#include "process.h"
#include "scheduler.h"

struct system {
    struct cpu cpu;
    struct memory mem;
    struct processes procs;
    enum scheduler_algorithm alg;
};

void print_system_table(struct system *sys);
enum scheduler_algorithm choix(void){
    int choice = 0;
    while( choice < 1 || choice > 4){
        printf("and  what scheduler to use\n");
        printf(" 1) for FCFS \n 2) for SJF \n 3) for priority \n 4) for round robin");
        scanf("%i",&choice);
    }
        switch (choice){
            case 1:return SCHED_ALG_FCFS;
            case 2:return SCHED_ALG_SJF;
            case 3:return SCHED_ALG_PRIORITY;
            case 4:return SCHED_ALG_ROUND_ROBIN;
        }
}
void sched_running(enum scheduler_algorithm alg){
    switch(alg){
        case SCHED_ALG_FCFS:
            printf("scheduler : FCFS\n");
            break;
        case SCHED_ALG_SJF:
            printf("scheduler : sjf\n");
            break;
        case SCHED_ALG_PRIORITY:
            printf("scheduler : priority\n");
            break;
        case SCHED_ALG_ROUND_ROBIN:
            printf("scheduler : round robin\n");
            break;
    }
}

struct task pick (enum scheduler_algorithm alg , struct processes *procs){
    switch(alg){
        case SCHED_ALG_FCFS: return sched_fcfs(procs);
        case SCHED_ALG_SJF:return sched_sjf(procs);
        case SCHED_ALG_PRIORITY:return sched_priority(procs);
        case SCHED_ALG_ROUND_ROBIN:return sched_round_robin(procs);
    }
}

int main(void) {
    printf("WELCOME TO ESINOS >:3\n By ZAAY\n");
    printf("please insert the number of processes needed\n");
    int nproc;
    scanf("%i",&nproc);
    int pagesz = 4;
    struct system sys = {0};
    srand(time(0));
    process_fill_random(&sys.procs, nproc);
    memory_fill_random(&sys.mem, VIRTUAL_SIZE / pagesz);
    
    enum scheduler_algorithm alg = choix();
    sys.alg=alg;

    while (true) {

        struct task current_task = pick(alg,&sys.procs);

        while (true) {
            print_system_table(&sys);
            if (process_are_all_finished(&sys.procs))
                goto summary;
            getchar();

            for (int i = 0; i < sys.procs.list_len; i++) {
                if (sys.procs.list[i].state == PROC_ARRIVED ||
                    sys.procs.list[i].state == PROC_RUNNING ||
                    sys.procs.list[i].state == PROC_ALLOCED) {
                    sys.procs.list[i].state = PROC_WAITING;
                }
            }

            if (current_task.proc == NULL) {
                struct interrupt intr = cpu_idle(&sys.cpu, &sys.procs);
                interrupt_handler(&intr);
                break;
            } else {
                if (current_task.proc->murder) {
                    current_task.proc->state = PROC_KILLED;
                    process_queue_shl(&sys.procs);
                    break;
                } else {
                    current_task.proc->state = PROC_RUNNING;
                }
                print_system_table(&sys);
                getchar();

                struct interrupt intr =
                    cpu_execute(&sys.cpu, &sys.procs, &sys.mem, &current_task);
                interrupt_handler(&intr);

                if ((intr.type == CPU_INTR_PARRIVED &&
                     sched_alg_is_interruptable(alg)) ||
                    intr.type == CPU_INTR_NONE || intr.type == CPU_INTR_PEXIT) {
                    break;
                }
            }
        }
    }

summary:
    // TODO: put the summary in here of gantt, wait/turnaround time, and eat

    return 0;
}

void print_system_table(struct system *sys) {
    // Assume that windows doesn't exist.
    printf("\e[1;1H\e[2J");
    printf("cpu clock: %i\n", sys->cpu.clock);
    sched_running(sys->alg);

    printf("processes:\n");
    printf(" ---------------------------------------------------------------- "
           "     -------------------- \n");
    printf(
        "| pid | priority | arrival (T) | alloc (T) | exec (T) |  state   |");
    printf("    | logical | physical |\n");
    for (int i = 0; i < sys->procs.list_len; i++) {
        printf(
            " ---------------------------------------------------------------- "
            "     -------------------- \n");
        printf(
            "|  %i  |    %02i    |      %02i     |    %02i     |    %02i    | "
            "%-8s |"
            "    |    %02i   |    %02i    |\n",
            sys->procs.list[i].pid, sys->procs.list[i].priority,
            sys->procs.list[i].arrival_time, sys->procs.list[i].allocation_time,
            sys->procs.list[i].execution_time,
            process_state_strings[sys->procs.list[i].state],
            sys->procs.list[i].allocation_address,
            memory_translate(&sys->mem, sys->procs.list[i].allocation_address));
    }
    printf(" ---------------------------------------------------------------- "
           "     -------------------- \n");

    printf("queue:");
    for (int i = 0; i < sys->procs.queue_len; i++) {
        printf(" P%i", sys->procs.queue[i]->pid);
    }
    printf("\n\n");

    printf("page table:                  tlb:\n");
    printf(" -----------------------      -------------- \n");
    printf("| page | frame |  used  |    | page | frame |\n");
    for (int i = 0; i < sys->mem.page_table_len; i++) {
        printf(" ----------------------- ");
        if (i <= sys->mem.page_table_len / 2) {
            printf("     -------------- ");
        }
        printf("\n");

        printf("|   %i  |   %i   | %-6s |", i, sys->mem.page_table[i].frame,
               sys->mem.page_table[i].used ? "true" : "false");

        if (i < sys->mem.page_table_len / 2) {
            printf("    |   %i  |   %i   |", sys->mem.tlb[i].page,
                   sys->mem.tlb[i].frame);
        }
        printf("\n");
    }
    printf(" ----------------------- \n");
    printf("\n");
}
