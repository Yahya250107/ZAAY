#include "user.h"
#include "kernel.h"

struct interrupt_ctx tasks_greet_user(struct cpu *cpu) {
    struct interrupt_ctx in;

    switch (cpu->regs.r1) {
    case 0:
        cpu->regs.r1 = 1;
        in = cpu_syscall(SCN_PUTC, '>');
        break;

    case 1:
        cpu->regs.r1 = 2;
        in = cpu_syscall(SCN_GETC, 0);
        break;

    case 2:
        if (cpu->regs.r0 == UINT32_MAX) {
            cpu->regs.r1 = 4;
            in = cpu_syscall(SCN_EXIT, 0);
        } else {
            cpu->regs.r1 = 3;
            in = cpu_syscall(SCN_PUTC, cpu->regs.r0);
        }
        break;

    case 3:
        cpu->regs.r1 = 4;
        in = cpu_syscall(SCN_PUTC, '\n');
        break;
    default:
        in = cpu_syscall(SCN_EXIT, 0);
        break;
    }

    return in;
}
