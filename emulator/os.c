#include "os.h"
#include <string.h>
#include <stdio.h>

/* Stack area starts at 0xC000, each task gets TASK_STACK_SIZE bytes */
#define STACK_AREA_BASE  0xC000

/* ── init ────────────────────────────────────────────── */
void os_init(OS *os, CPU *cpu) {
    memset(os, 0, sizeof(OS));
    os->cpu          = cpu;
    os->current_task = -1;
}

/* ── create task ─────────────────────────────────────── */
int os_create_task(OS *os, const char *name,
                   const uint8_t *prog, uint16_t prog_size,
                   uint16_t load_addr)
{
    if (os->task_count >= MAX_TASKS) {
        fprintf(stderr, "[OS] Max tasks reached\n");
        return -1;
    }

    int tid = os->task_count++;
    TCB *t  = &os->tasks[tid];

    t->tid        = tid;
    t->state      = TASK_READY;
    t->stack_base = STACK_AREA_BASE + tid * TASK_STACK_SIZE;
    strncpy(t->name, name, sizeof(t->name)-1);

    /* load program into memory */
    cpu_load_program(os->cpu, prog, prog_size, load_addr);

    /* init saved registers for first context-switch-in */
    memset(&t->saved_regs, 0, sizeof(Registers));
    t->saved_regs.PC = load_addr;
    t->saved_regs.SP = t->stack_base + TASK_STACK_SIZE - 2;

    printf("[OS] Task %d '%s' created  load=0x%04X  stack=0x%04X\n",
           tid, name, load_addr, t->saved_regs.SP);
    return tid;
}

/* ── context switch helpers ─────────────────────────── */
static void save_context(OS *os, int tid) {
    os->tasks[tid].saved_regs = os->cpu->regs;
}

static void restore_context(OS *os, int tid) {
    os->cpu->regs   = os->tasks[tid].saved_regs;
    os->cpu->halted  = 0;
    os->cpu->yielded = 0;
}

/* ── pick next ready task (round-robin) ─────────────── */
static int next_task(OS *os) {
    int start = (os->current_task + 1) % MAX_TASKS;
    for (int i = 0; i < MAX_TASKS; i++) {
        int idx = (start + i) % MAX_TASKS;
        if (os->tasks[idx].state == TASK_READY ||
            os->tasks[idx].state == TASK_RUNNING)
            return idx;
    }
    return -1; /* no runnable task */
}

/* ── os_run: keep scheduling until all tasks done ────── */
void os_run(OS *os, int max_steps_per_task) {
    printf("\n[OS] Starting scheduler  tasks=%d\n", os->task_count);
    printf("─────────────────────────────────────────\n");

    while (1) {
        int tid = next_task(os);
        if (tid == -1) {
            printf("[OS] All tasks completed. System idle.\n");
            break;
        }

        /* context switch in (only print a real "switch" if task changed) */
        if (os->current_task != tid) {
            if (os->current_task >= 0 &&
                os->tasks[os->current_task].state == TASK_RUNNING)
                os->tasks[os->current_task].state = TASK_READY;

            printf("\n[OS tick=%u] Context switch → Task %d '%s'\n",
                   os->tick, tid, os->tasks[tid].name);
            restore_context(os, tid);
            os->tasks[tid].state = TASK_RUNNING;
            os->current_task = tid;
        } else {
            /* same task resumed for a new quantum (no other task is ready) */
            printf("\n[OS tick=%u] Task %d '%s' resumes (only runnable task)\n",
                   os->tick, tid, os->tasks[tid].name);
            os->tasks[tid].state = TASK_RUNNING;
        }

        TCB *t = &os->tasks[tid];
        uint32_t steps_before = os->cpu->cycles;

        /* run up to max_steps_per_task instructions */
        for (int s = 0; s < max_steps_per_task; s++) {
            int ret = cpu_step(os->cpu);

            if (os->cpu->yielded) {
                t->yield_count++;
                printf("[OS] Task %d '%s' yielded  (yield#%u)\n",
                       tid, t->name, t->yield_count);
                save_context(os, tid);
                t->state = TASK_READY;
                break;
            }

            if (ret == 1 || os->cpu->halted) {
                printf("[OS] Task %d '%s' halted  cycles=%u\n",
                       tid, t->name, os->cpu->cycles);
                save_context(os, tid);
                t->state = TASK_DONE;
                break;
            }

            if (ret < 0) {
                fprintf(stderr, "[OS] Task %d '%s' CPU error\n", tid, t->name);
                t->state = TASK_DONE;
                break;
            }
        }

        t->total_cycles += (os->cpu->cycles - steps_before);

        /* if task didn't yield or halt, it used its quantum */
        if (t->state == TASK_RUNNING) {
            printf("[OS] Task %d '%s' quantum expired → preempt\n", tid, t->name);
            save_context(os, tid);
            t->state = TASK_READY;
        }

        os->tick++;
    }

    printf("─────────────────────────────────────────\n");
    os_dump(os, stdout);
}

/* ── dump task table ─────────────────────────────────── */
void os_dump(const OS *os, FILE *out) {
    fprintf(out, "\n[OS] Task summary:\n");
    fprintf(out, "  %-4s %-12s %-10s %-8s %-8s\n",
            "TID","NAME","STATE","YIELDS","CYCLES");
    for (int i = 0; i < os->task_count; i++) {
        const TCB *t = &os->tasks[i];
        const char *st = t->state == TASK_DONE    ? "DONE"    :
                         t->state == TASK_READY   ? "READY"   :
                         t->state == TASK_RUNNING ? "RUNNING" : "EMPTY";
        fprintf(out, "  %-4d %-12s %-10s %-8u %-8u\n",
                t->tid, t->name, st, t->yield_count, t->total_cycles);
    }
}
