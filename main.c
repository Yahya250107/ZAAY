#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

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
    int nproc=3;
    for(int i = 0; i < nproc ; i++){
        sys.procs[i].pid=i;
        sys.procs[i].execution_time=rand()%10+1;
        sys.procs[i].priority=rand()%10;
        sys.procs[i].state=PROC_WAITING;
        printf("created process P%i cycle %i , priority %i \n",i,sys.procs[i].execution_time,sys.procs[i].priority);
    }
    while(true){
        struct task t =sched_fcfs(sys.procs, nproc);
        if (t.proc==NULL)break;
        struct interrupt tacos=cpu_execute(&sys.cpu, &t);
        switch (tacos.type) {
            case CPU_INTR_PEXIT:
                t.proc->state=PROC_FINISHED;
                printf("process finished P%i exit time = %i\n",t.proc->pid,*(int *)tacos.data);
                break;
            case CPU_INTR_NONE:
                break;
        }
    }
    return 0;
}
