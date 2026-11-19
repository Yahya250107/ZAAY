#include <stddef.h>
#include <stdbool.h>

#include "cpu.h"

struct interrupt cpu_execute(struct cpu *cpu, struct task *task) {
    struct interrupt intr;

    while (true) {
        if (task->proc->execution_time == 0) {
            intr.type = CPU_INTR_PEXIT;
            intr.data = (void *)&cpu->cycle_count;
            break;
        } else if (task->cpu_time == 0) {
            intr.type = CPU_INTR_NONE;
            intr.data = NULL;
            break;
        }

        cpu->cycle_count++;
        task->proc->execution_time--;
        task->cpu_time--;
    }

    return intr;
}
