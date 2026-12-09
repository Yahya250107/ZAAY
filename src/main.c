#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_NUM_PROCS 8u

#define VIRTUAL_SIZE 16
#define PHYSICAL_SIZE 32
#define MAX_NUM_PAGES 4
#define MAX_NUM_FRAMES 8
#define MAX_NUM_TLB_ENTRIES 4

#define QUANTUM 4

static const char *process_state_strings[] = {"NOSTATE", "ARRIVED", "WAITING",
                                              "RUNNING", "ALLOCED", "FINISHED",
                                              "KILLED"};
enum process_state {
    PROC_NOSTATE = 0,
    PROC_ARRIVED = 1,
    PROC_WAITING = 2,
    PROC_RUNNING = 3,
    PROC_ALLOCED = 4,
    PROC_FINISHED = 5,
    PROC_KILLED = 6,
};

struct process {
    int pid;
    int priority;
    int arrival_time;
    int execution_time;
    int allocation_time;
    int allocation_address;
    enum process_state state;
    bool murder;
};

struct processes {
    struct process list[MAX_NUM_PROCS];
    struct process *queue[MAX_NUM_PROCS];
    int list_len;
    int queue_len;
};

struct task {
    struct process *proc;
    int duration;
};

struct cpu {
    int clock;
};

enum scheduler_algorithm {
    SCHED_ALG_SJF,
    SCHED_ALG_FCFS,
    SCHED_ALG_PRIORITY,
    SCHED_ALG_ROUND_ROBIN,
};

enum interrupt_type {
    CPU_INTR_NONE,
    CPU_INTR_PARRIVED,
    CPU_INTR_PEXIT,
    CPU_INTR_ALLOC,
};

struct interrupt {
    enum interrupt_type type;
    void *data0;
    void *data1;
    void *data2;
};

struct pte {
    int frame;
    bool used;
};

struct tlb_entry {
    int page;
    int frame;
};

struct memory {
    struct pte page_table[MAX_NUM_PAGES];
    struct tlb_entry tlb[MAX_NUM_TLB_ENTRIES];
    int page_table_len;
};

struct system {
    struct cpu cpu;
    struct memory mem;
    struct processes procs;
};

struct interrupt cpu_execute(struct cpu *cpu, struct processes *procs,
                             struct memory *mem, struct task *t);
struct interrupt cpu_idle(struct cpu *cpu, struct processes *procs);
void interrupt_handler(struct interrupt *intr);

struct task sched_fcfs(struct processes *procs);
struct task sched_priority(struct processes *procs);
struct task sched_round_robin(struct processes *procs);
bool sched_alg_is_interruptable(enum scheduler_algorithm alg);

void process_fill_random(struct processes *procs, int nproc);
void process_queue_add(struct processes *procs, struct process *addend);
void process_queue_shl(struct processes *procs);
void process_queue_rol(struct processes *procs);
bool process_are_all_finished(struct processes *procs);

int memory_translate(struct memory *mem, int logical);
bool memory_allocate(struct memory *mem, int logical);
void memory_free(struct memory *mem, int logical);
void memory_fill_random(struct memory *mem, int page_table_len);
bool memory_is_frame_mapped(struct memory *mem, int frame);

void print_system_table(struct system *sys);

int main(void) {
    int nproc = 3;
    int pagesz = 4;
    struct system sys = {0};
    srand(time(0));
    process_fill_random(&sys.procs, nproc);
    memory_fill_random(&sys.mem, VIRTUAL_SIZE / pagesz);

    while (true) {
        enum scheduler_algorithm alg = SCHED_ALG_PRIORITY;
        struct task current_task = sched_priority(&sys.procs);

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

struct interrupt cpu_execute(struct cpu *cpu, struct processes *procs,
                             struct memory *mem, struct task *t) {
    struct interrupt intr = {
        .type = CPU_INTR_NONE, .data0 = NULL, .data1 = NULL, .data2 = NULL};

    while (true) {
        if (t->proc->execution_time == 0) {
            t->proc->execution_time = -1;
            intr.type = CPU_INTR_PEXIT;
            intr.data0 = (void *)procs;
            intr.data1 = (void *)mem;
            intr.data2 = (void *)t->proc;
            return intr;
        }

        if (t->duration == 0) {
            t->duration = -1;
            intr.type = CPU_INTR_NONE;
            intr.data0 = (void *)procs;
            intr.data1 = (void *)t->proc;
            return intr;
        }

        for (int i = 0; i < procs->list_len; i++) {
            if (procs->list[i].arrival_time == 0) {
                procs->list[i].arrival_time = -1;
                intr.type = CPU_INTR_PARRIVED;
                intr.data0 = (void *)procs;
                intr.data1 = (void *)&procs->list[i];
                return intr;
            }
        }
        for (int i = 0; i < procs->list_len; i++) {
            if (procs->list[i].arrival_time > 0)
                procs->list[i].arrival_time--;
        }

        if (t->proc->allocation_time == 0) {
            t->proc->allocation_time = -1;
            intr.type = CPU_INTR_ALLOC;
            intr.data0 = (void *)procs;
            intr.data1 = (void *)mem;
            intr.data2 = (void *)t->proc;
            return intr;
        } else if (t->proc->allocation_time > 0) {
            t->proc->allocation_time--;
        }

        cpu->clock++;
        t->duration--;
        t->proc->execution_time--;
    }

    return intr;
}

struct interrupt cpu_idle(struct cpu *cpu, struct processes *procs) {
    struct interrupt intr = {
        .type = CPU_INTR_NONE, .data0 = NULL, .data1 = NULL, .data2 = NULL};

    while (true) {
        for (int i = 0; i < procs->list_len; i++) {
            if (procs->list[i].arrival_time == 0) {
                procs->list[i].arrival_time = -1;
                intr.type = CPU_INTR_PARRIVED;
                intr.data0 = (void *)procs;
                intr.data1 = (void *)&procs->list[i];
                return intr;
            }
        }
        for (int i = 0; i < procs->list_len; i++) {
            if (procs->list[i].arrival_time > 0)
                procs->list[i].arrival_time--;
        }

        cpu->clock++;
    }
}

void interrupt_handler(struct interrupt *intr) {
    if (intr->type == CPU_INTR_PEXIT) {
        struct processes *procs = (struct processes *)intr->data0;
        struct memory *mem = (struct memory *)intr->data1;
        struct process *current_proc = (struct process *)intr->data2;

        current_proc->state = PROC_FINISHED;
        memory_free(mem, current_proc->allocation_address);
        process_queue_shl(procs);
    } else if (intr->type == CPU_INTR_PARRIVED) {
        struct processes *procs = (struct processes *)intr->data0;
        struct process *arrived_proc = (struct process *)intr->data1;

        arrived_proc->state = PROC_ARRIVED;
        process_queue_add(procs, arrived_proc);
    } else if (intr->type == CPU_INTR_NONE) {
        struct processes *procs = (struct processes *)intr->data0;
        struct process *current_proc = (struct process *)intr->data1;

        current_proc->state = PROC_WAITING;
        process_queue_rol(procs);
    } else if (intr->type == CPU_INTR_ALLOC) {
        // TODO: Use procs for Optimal
        struct processes *procs = (struct processes *)intr->data0;
        struct memory *mem = (struct memory *)intr->data1;
        struct process *current_proc = (struct process *)intr->data2;

        current_proc->state = PROC_ALLOCED;
        bool success = memory_allocate(mem, current_proc->allocation_address);
        if (!success)
            current_proc->murder = true;
    }
}

struct task sched_fcfs(struct processes *procs) {
    struct task t = {.proc = NULL, .duration = 0};

    if (procs->queue_len > 0) {
        t.proc = procs->queue[0];
        t.duration = procs->queue[0]->execution_time;
    }

    return t;
}

struct task sched_priority(struct processes *procs) {
    struct task t = {.proc = NULL, .duration = 0};

    int starting_index = -1;
    for (int i = 0; i < procs->list_len; i++) {
        if (procs->list[i].state != PROC_NOSTATE &&
            procs->list[i].state != PROC_FINISHED &&
            procs->list[i].state != PROC_KILLED) {
            starting_index = i;
            break;
        }
    }
    if (starting_index == -1)
        return t;

    int best_index = starting_index;
    for (int i = starting_index; i < procs->list_len; i++) {
        if (procs->list[i].state != PROC_NOSTATE &&
            procs->list[i].state != PROC_FINISHED &&
            procs->list[i].state != PROC_KILLED &&
            procs->list[i].priority > procs->list[best_index].priority) {
            best_index = i;
        }
    }
    t.proc = &procs->list[best_index];
    t.duration = procs->list[best_index].execution_time;

    return t;
}

struct task sched_round_robin(struct processes *procs) {
    struct task t = {.proc = NULL, .duration = 0};

    if (procs->queue_len > 0) {
        t.proc = procs->queue[0];
        t.duration = QUANTUM;
    }

    return t;
}

bool sched_alg_is_interruptable(enum scheduler_algorithm alg) {
    return alg == SCHED_ALG_SJF || alg == SCHED_ALG_PRIORITY;
}

void process_queue_add(struct processes *procs, struct process *addend) {
    procs->queue_len++;
    procs->queue[procs->queue_len - 1] = addend;
}

void process_queue_shl(struct processes *procs) {
    for (int i = 0; i < procs->queue_len - 1; i++) {
        procs->queue[i] = procs->queue[i + 1];
    }
    procs->queue_len--;
}

void process_queue_rol(struct processes *procs) {
    struct process *first_proc = procs->queue[0];
    process_queue_shl(procs);
    process_queue_add(procs, first_proc);
}

bool process_are_all_finished(struct processes *procs) {
    bool all_finished = true;
    for (int i = 0; i < procs->list_len; i++) {
        if (procs->list[i].state != PROC_FINISHED &&
            procs->list[i].state != PROC_KILLED) {
            all_finished = false;
            break;
        }
    }
    return all_finished;
}

void process_fill_random(struct processes *procs, int nproc) {
    procs->list_len = nproc;
    procs->queue_len = 0;
    for (int i = 0; i < procs->list_len; i++) {
        procs->queue[i] = NULL;
        procs->list[i].pid = i;
        procs->list[i].priority = rand() % 20 + 1;
        procs->list[i].arrival_time = rand() % 10;
        procs->list[i].execution_time = rand() % 10 + 1;
        procs->list[i].allocation_time = rand() % procs->list[i].execution_time;
        procs->list[i].allocation_address = rand() % VIRTUAL_SIZE;
        procs->list[i].state = PROC_NOSTATE;
    }
}

int memory_translate(struct memory *mem, int logical) {
    int pagesz = VIRTUAL_SIZE / mem->page_table_len;
    int page = logical / pagesz;
    int offset = logical % pagesz;
    int frame = mem->page_table[page].frame;
    // add tlb thing somewhere here i think

    int physical = frame * pagesz + offset;
    return physical;
}

bool memory_allocate(struct memory *mem, int logical) {
    int pagesz = VIRTUAL_SIZE / mem->page_table_len;
    int page = logical / pagesz;
    if (mem->page_table[page].used) {
        return false;
    } else {
        mem->page_table[page].used = true;
        return true;
    }
}

void memory_free(struct memory *mem, int logical) {
    int pagesz = VIRTUAL_SIZE / mem->page_table_len;
    int page = logical / pagesz;
    mem->page_table[page].used = false;
}

bool memory_is_frame_mapped(struct memory *mem, int frame) {
    int mapped = false;
    for (int i = 0; i < mem->page_table_len; i++) {
        if (mem->page_table[i].frame == frame) {
            mapped = true;
            break;
        }
    }
    return mapped;
}

void memory_fill_random(struct memory *mem, int page_table_len) {
    mem->page_table_len = page_table_len;
    for (int i = 0; i < mem->page_table_len; i++) {
        int frame = rand() % (page_table_len * 2);
        while (memory_is_frame_mapped(mem, frame)) {
            frame = rand() % (page_table_len * 2);
        }
        mem->page_table[i].frame = frame;
        mem->page_table[i].used = false;
    }
}

void print_system_table(struct system *sys) {
    // Assume that windows doesn't exist.
    printf("\e[1;1H\e[2J");
    printf("cpu clock: %i\n", sys->cpu.clock);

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
