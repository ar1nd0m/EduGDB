#ifndef OS_H
#define OS_H

#include "cpu.h"
#include <stdint.h>
#include <stdio.h>

/* ─── Config ─────────────────────────────────────────── */
#define MAX_TASKS       3
#define TASK_STACK_SIZE 512     /* bytes per task stack    */

/* ─── Task states ────────────────────────────────────── */
typedef enum {
    TASK_EMPTY   = 0,
    TASK_READY   = 1,
    TASK_RUNNING = 2,
    TASK_DONE    = 3,
} TaskState;

/* ─── Task Control Block (TCB) ───────────────────────── */
typedef struct {
    int       tid;
    char      name[16];
    TaskState state;
    Registers saved_regs;       /* saved on yield/switch   */
    uint16_t  stack_base;       /* where stack lives in mem*/
    uint32_t  yield_count;
    uint32_t  total_cycles;
} TCB;

/* ─── OS ─────────────────────────────────────────────── */
typedef struct {
    TCB      tasks[MAX_TASKS];
    int      current_task;      /* index of running task   */
    int      task_count;
    CPU     *cpu;               /* shared CPU              */
    uint32_t tick;
} OS;

/* ─── API ────────────────────────────────────────────── */
void os_init       (OS *os, CPU *cpu);
int  os_create_task(OS *os, const char *name,
                    const uint8_t *prog, uint16_t prog_size,
                    uint16_t load_addr);
void os_run        (OS *os, int max_steps_per_task);
void os_dump       (const OS *os, FILE *out);

#endif /* OS_H */
