#include <stddef.h>

#include "cpu.h"

struct interrupt cpu_execute(struct cpu *cpu, struct task *task){
    struct interrupt in;
    while (task->cpu_time > 0 && task->proc->execution_time >0){
        task->cpu_time--;
        task->proc->execution_time--;
        cpu->cycle_count++;
    }
    if (task->proc->execution_time==0){
        in.type=CPU_INTR_PEXIT;
        in.data=&cpu->cycle_count;
        }
    else if (task->cpu_time==0 ){
        in.type=CPU_INTR_NONE;
        in.data = NULL;
    }
    return in;
}
