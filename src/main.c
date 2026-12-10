#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cpu.h"
#include "memory.h"
#include "fs.h"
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
        printf("Choose a CPU scheduling algorithm\n");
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

static void print_gantt(const struct cpu *cpu) {
    printf("gantt chart:\n");
    int t = 0;
    while (t < cpu->clock) { // 10 blocks per row
        int start = t, ends[10], n = 0;
        printf("|");
        while (t < cpu->clock && n < 10) {
            int pid = cpu->gantt[t];
            while (t < cpu->clock && cpu->gantt[t] == pid)
                t++;
            if (pid < 0)
                printf(" idle |");
            else
                printf("  P%i  |", pid);
            ends[n++] = t;
        }
        printf("\n%-2i", start);
        for (int i = 0; i < n; i++)
            printf("%*i", i ? 7 : 6, ends[i]);
        printf("\n\n");
    }
}

static void print_eat(const struct memory *mem) {
    if (mem->accesses == 0)
        return;
    double h = (double)mem->hits / mem->accesses;
    double p = (double)mem->faults / mem->accesses;
    double eat = h * (TLB_TIME_NS + MEM_TIME_NS) +
                 (1 - h) * (TLB_TIME_NS + 2 * MEM_TIME_NS);
    printf("TLB hit ratio: %.2f   page fault rate: %.2f\n", h, p);
    printf("EAT (TLB only):         %.2f ns\n", eat);
    printf("EAT (with page faults): %.2f ns\n", eat + p * FAULT_TIME_NS);
}

static int run_os_simulation(void) {
