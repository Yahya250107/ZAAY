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
    return SCHED_ALG_FCFS;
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
    return (struct task){.proc = NULL, .duration = 0};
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
    printf("Please enter the number of processes (1-%u): ", MAX_NUM_PROCS);

    int nproc;
    if (scanf("%d", &nproc) != 1 || nproc < 1 ||
        nproc > (int)MAX_NUM_PROCS) {
        printf("Invalid number of processes.\n");
        return 1;
    }

    int pagesz = 4;
    struct system sys = {0};

    srand((unsigned int)time(NULL));
    process_fill_random(&sys.procs, nproc);
    memory_fill_random(&sys.mem, VIRTUAL_SIZE / pagesz);

    enum scheduler_algorithm alg = choix();
    sys.alg = alg;

    int repl = 0;
    while (repl < 1 || repl > 2) {
        printf("\nPage replacement algorithm\n");
        printf("1) FIFO\n");
        printf("2) LRU\n");
        printf("> ");

        if (scanf("%d", &repl) != 1) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            repl = 0;
        }
    }

    sys.mem.lru = repl == 2;

    while (true) {
        struct task current_task = pick(alg, &sys.procs);

        while (true) {
            print_system_table(&sys);

            if (process_are_all_finished(&sys.procs))
                goto summary;

            printf("Press Enter to continue...");
            getchar();

            for (int i = 0; i < sys.procs.list_len; i++) {
                if (sys.procs.list[i].state == PROC_ARRIVED ||
                    sys.procs.list[i].state == PROC_RUNNING ||
                    sys.procs.list[i].state == PROC_ALLOCED ||
                    sys.procs.list[i].state == PROC_ACCESSED) {
                    sys.procs.list[i].state = PROC_WAITING;
                }
            }

            if (current_task.proc == NULL) {
                struct interrupt intr = cpu_idle(&sys.cpu, &sys.procs);
                interrupt_handler(&intr);
                break;
            }

            if (current_task.proc->murder) {
                current_task.proc->state = PROC_KILLED;
                process_queue_shl(&sys.procs);
                break;
            }

            current_task.proc->state = PROC_RUNNING;
            print_system_table(&sys);

            printf("Press Enter to execute the CPU...");
            getchar();

            struct interrupt intr =
                cpu_execute(&sys.cpu, &sys.procs, &sys.mem,
                            &current_task);
            interrupt_handler(&intr);

            if ((intr.type == CPU_INTR_PARRIVED &&
                 sched_alg_is_interruptable(alg)) ||
                intr.type == CPU_INTR_NONE ||
                intr.type == CPU_INTR_PEXIT) {
                break;
            }
        }
    }

summary:
    printf("\n=== Simulation Summary ===\n");
    print_gantt(&sys.cpu);
    print_eat(&sys.mem);

    return 0;
}

static void run_tlb_demo(void) {
    struct memory mem = {0};
    const int addresses[] = {0, 0, 4, 4, 8, 8, 4, 4};

    memory_fill_random(&mem, MAX_NUM_PAGES);

    printf("\n=== TLB Demonstration ===\n");
    printf("Logical address | Page | TLB result | Frame\n");
    printf("-------------------------------------------\n");

    for (int i = 0; i < (int)(sizeof(addresses) / sizeof(addresses[0])); i++) {
        int page = addresses[i] / (VIRTUAL_SIZE / mem.page_table_len);
        bool hit = false;

        for (int j = 0; j < MAX_NUM_TLB_ENTRIES; j++) {
            if (mem.tlb[j].page == page)
                hit = true;
        }

        memory_access(&mem, addresses[i]);

        printf("%14d | %4d | %-10s | %5d\n",
               addresses[i], page,
               hit ? "HIT" : "MISS",
               mem.page_table[page].frame);
    }

    printf("\nTLB entries:\n");
    for (int i = 0; i < MAX_NUM_TLB_ENTRIES; i++) {
        printf("Slot %d: page=%d frame=%d\n",
               i, mem.tlb[i].page, mem.tlb[i].frame);
    }

    printf("TLB hits: %d / %d accesses\n", mem.hits, mem.accesses);
}

static void run_paging_demo(void) {
    struct memory mem = {0};
    const int addresses[] = {0, 4, 8, 12, 0, 4, 8, 12};

    memory_fill_random(&mem, MAX_NUM_PAGES);

    printf("\n=== Paging Demonstration (FIFO) ===\n");
    printf("Logical | Page | Frame | Result\n");
    printf("--------------------------------\n");

    for (int i = 0; i < (int)(sizeof(addresses) / sizeof(addresses[0])); i++) {
        int page = addresses[i] / (VIRTUAL_SIZE / mem.page_table_len);
        bool fault = mem.page_table[page].frame < 0;

        memory_access(&mem, addresses[i]);

        printf("%7d | %4d | %5d | %s\n",
               addresses[i], page,
               mem.page_table[page].frame,
               fault ? "PAGE FAULT" : "PAGE HIT");
    }

    printf("\nPage table:\n");
    for (int i = 0; i < mem.page_table_len; i++) {
        printf("Page %d -> Frame %d\n",
               i, mem.page_table[i].frame);
    }

    printf("Page faults: %d / %d accesses\n",
           mem.faults, mem.accesses);
}

static void run_eat_demo(void) {
    struct memory mem = {0};
    const int addresses[] = {0, 0, 4, 4, 8, 8, 4, 4, 12, 12};

    memory_fill_random(&mem, MAX_NUM_PAGES);

    for (int i = 0; i < (int)(sizeof(addresses) / sizeof(addresses[0])); i++) {
        memory_access(&mem, addresses[i]);
    }

    printf("\n=== Effective Access Time (EAT) Demonstration ===\n");
    print_eat(&mem);

    printf("Assumptions: TLB=%g ns, memory=%g ns, page fault=%g ns\n",
           TLB_TIME_NS, MEM_TIME_NS, FAULT_TIME_NS);
}

static void run_scheduler_demo(void) {
    const char *names[] = {"FCFS", "SJF", "Priority", "Round Robin"};

    enum scheduler_algorithm algorithms[] = {
        SCHED_ALG_FCFS,
        SCHED_ALG_SJF,
        SCHED_ALG_PRIORITY,
        SCHED_ALG_ROUND_ROBIN
    };

    const int bursts[] = {6, 3, 5, 2};
    const int priorities[] = {2, 4, 1, 3};

    printf("\n=== CPU Scheduler Demonstration ===\n");
    printf("Sample processes: P0(6, priority 2), P1(3, priority 4), ");
    printf("P2(5, priority 1), P3(2, priority 3)\n");

    for (int a = 0; a < 4; a++) {
        struct processes procs = {0};
        struct task task;

        procs.list_len = 4;

        for (int i = 0; i < 4; i++) {
            procs.list[i].pid = i;
            procs.list[i].execution_time = bursts[i];
            procs.list[i].priority = priorities[i];
            procs.list[i].state = PROC_ARRIVED;

            process_queue_add(&procs, &procs.list[i]);
        }

        printf("%s order: ", names[a]);

        if (algorithms[a] == SCHED_ALG_FCFS) {
            while (procs.queue_len > 0) {
                task = sched_fcfs(&procs);
                printf("P%d(%d) ", task.proc->pid, task.duration);
                process_queue_shl(&procs);
            }
        } else if (algorithms[a] == SCHED_ALG_ROUND_ROBIN) {
            while (procs.queue_len > 0) {
                task = sched_round_robin(&procs);
                int slice = task.duration;
                if (slice > task.proc->execution_time)
                    slice = task.proc->execution_time;
                printf("P%d(%d) ", task.proc->pid, slice);
                task.proc->execution_time -= slice;
                if (task.proc->execution_time == 0)
                    process_queue_shl(&procs);
                else
                    process_queue_rol(&procs);
            }
            printf("[quantum=%d]", QUANTUM);
        } else {
            for (int i = 0; i < 4; i++) {
                task = algorithms[a] == SCHED_ALG_SJF
                           ? sched_sjf(&procs)
                           : sched_priority(&procs);

                if (!task.proc)
                    break;

                printf("P%d(%d) ", task.proc->pid, task.duration);
                task.proc->state = PROC_FINISHED;
            }
        }

        printf("\n");
    }
}

int main(void) {
    int choice = -1;

    setvbuf(stdin, NULL, _IONBF, 0);
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    while (choice != 0) {
        printf("\nMain menu\n");
        printf("1) Full operating system simulation\n");
        printf("2) File system (inode allocation)\n");
        printf("3) TLB demonstration\n");
        printf("4) Effective Access Time (EAT) demonstration\n");
        printf("5) Paging demonstration\n");
        printf("6) CPU scheduler demonstration\n");
        printf("0) Exit\n");
        printf("> ");

        if (scanf("%d", &choice) != 1) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            choice = -1;
            continue;
        }

        switch (choice) {
        case 1:
            run_os_simulation();
            break;
        case 2:
            fs_demo_menu();
            break;
        case 3:
            run_tlb_demo();
            break;
        case 4:
            run_eat_demo();
            break;
        case 5:
            run_paging_demo();
            break;
        case 6:
            run_scheduler_demo();
            break;
        case 0:
            printf("Exiting the simulator.\n");
            break;
        default:
            printf("Invalid selection. Please choose 0-7.\n");
            break;
        }
    }

    return 0;
}

void print_system_table(struct system *sys) {
    printf("\033[1;1H\033[2J");
    printf("CPU clock: %i\n", sys->cpu.clock);
    sched_running(sys->alg);

    printf("\nProcesses:\n");
    printf(" ------------------------------------------------------------------------------ "
           "     -------------------- \n");
    printf("| pid | priority | arrival (T) | alloc (T) | maccess (T) | exec (T) |  state   |");
    printf("    | logical | physical |\n");

    for (int i = 0; i < sys->procs.list_len; i++) {
        bool translate = sys->procs.list[i].memory_access_time == -1;
        printf(" ------------------------------------------------------------------------------ "
               "     -------------------- \n");

        printf("|  %i  |    %02i    |      %02i     |    %02i     |      %02i     |    %02i    | "
               "%-8s |    |    %02i   |    %02i    |\n",
               sys->procs.list[i].pid,
               sys->procs.list[i].priority,
               sys->procs.list[i].arrival_time,
               sys->procs.list[i].allocation_time,
               sys->procs.list[i].memory_access_time,
               sys->procs.list[i].execution_time,
               process_state_strings[sys->procs.list[i].state],
               sys->procs.list[i].allocation_address,
               translate ? memory_translate(&sys->mem, sys->procs.list[i].allocation_address) : -1);
    }

    printf(" ------------------------------------------------------------------------------ "
           "     -------------------- \n");

    printf("\nQueue:");
    for (int i = 0; i < sys->procs.queue_len; i++) {
        printf(" P%i", sys->procs.queue[i]->pid);
    }
    printf("\n\n");

    printf("%s | accesses: %i  TLB hits: %i  page faults: %i\n\n",
           sys->mem.lru ? "LRU" : "FIFO",
           sys->mem.accesses,
           sys->mem.hits,
           sys->mem.faults);

    printf("Page table:                  TLB:\n");
    printf(" -----------------------      -------------- \n");
    printf("| page | frame |  used  |    | page | frame |\n");

    for (int i = 0; i < sys->mem.page_table_len; i++) {
        printf(" ----------------------- ");

        if (i <= sys->mem.page_table_len / 2) {
            printf("     -------------- ");
        }

        printf("\n");

        printf("|   %i  |  %2i   | %-6s |",
               i,
               sys->mem.page_table[i].frame,
               sys->mem.page_table[i].used ? "true" : "false");

        if (i < sys->mem.page_table_len / 2) {
            printf("    |  %2i  |  %2i   |",
                   sys->mem.tlb[i].page,
                   sys->mem.tlb[i].frame);
        }

        printf("\n");
    }

    printf(" ----------------------- \n\n");
}
