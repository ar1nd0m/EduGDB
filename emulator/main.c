#include "cpu.h"
#include "os.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ═══════════════════════════════════════════════════════
   Demo programs (hand-assembled bytecode)
   ═══════════════════════════════════════════════════════ */

/*
  Task A: Count from 0 to 4, printing each value, then HLT
  Load address: 0x0000
    0x0000: MOVI R0, 0       ; counter
    0x0004: MOVI R1, 5       ; limit
  loop @ 0x0008:
    0x0008: PRINT R0         ; print counter
    0x000A: ADDI R0, 1       ; counter++
    0x000E: CMP  R0, R1      ; compare
    0x0011: JZ   end(0x0018) ; if R0==R1 stop
    0x0014: YIELD             ; give up CPU
    0x0015: JMP  loop(0x0008)
  end @ 0x0018:
    0x0018: HLT
*/
static const uint8_t TASK_A[] = {
    0x02, 0x00, 0x00, 0x00,   /* MOVI R0, 0       0x0000 */
    0x02, 0x01, 0x05, 0x00,   /* MOVI R1, 5       0x0004 */
    /* loop @ 0x0008 */
    0x15, 0x00,               /* PRINT R0         0x0008 */
    0x04, 0x00, 0x01, 0x00,   /* ADDI R0, 1       0x000A */
    0x0B, 0x00, 0x01,         /* CMP  R0, R1      0x000E */
    0x0D, 0x18, 0x00,         /* JZ   end(0x0018) 0x0011 */
    0x14,                     /* YIELD            0x0014 */
    0x0C, 0x08, 0x00,         /* JMP  loop(0x0008)0x0015 */
    /* end @ 0x0018 */
    0xFF                      /* HLT              0x0018 */
};

/*
  Task B: Compute 3+4, print result, yield, print 42, HLT
  Load address: 0x0100
    0x0100: MOVI R0, 3
    0x0104: MOVI R1, 4
    0x0108: MOVI R2, 0
    0x010C: ADD  R2, R0
    0x010F: ADD  R2, R1
    0x0112: PRINT R2         → 7
    0x0114: YIELD
    0x0115: MOVI R3, 42
    0x0119: PRINT R3         → 42
    0x011B: HLT
*/
static const uint8_t TASK_B[] = {
    0x02, 0x00, 0x03, 0x00,   /* MOVI R0, 3       0x0100 */
    0x02, 0x01, 0x04, 0x00,   /* MOVI R1, 4       0x0104 */
    0x02, 0x02, 0x00, 0x00,   /* MOVI R2, 0       0x0108 */
    0x03, 0x02, 0x00,         /* ADD  R2, R0      0x010C */
    0x03, 0x02, 0x01,         /* ADD  R2, R1      0x010F */
    0x15, 0x02,               /* PRINT R2  (=7)   0x0112 */
    0x14,                     /* YIELD            0x0114 */
    0x02, 0x03, 0x2A, 0x00,   /* MOVI R3, 42      0x0115 */
    0x15, 0x03,               /* PRINT R3  (=42)  0x0119 */
    0xFF                      /* HLT              0x011B */
};

/*
  Task C: Countdown 3→1 with yields between each print
  Load address: 0x0200
    0x0200: MOVI R0, 3
    0x0204: MOVI R1, 0        ; zero comparator
  loop @ 0x0208:
    0x0208: PRINT R0
    0x020A: SUBI  R0, 1       ; R0--  (sets ZF if result==0)
    0x020E: JZ    end(0x0215)
    0x0211: YIELD
    0x0212: JMP   loop(0x0208)
  end @ 0x0215:
    0x0215: HLT
*/
static const uint8_t TASK_C[] = {
    0x02, 0x00, 0x03, 0x00,   /* MOVI R0, 3               0x0200 */
    0x02, 0x01, 0x00, 0x00,   /* MOVI R1, 0               0x0204 */
    /* loop @ 0x0208 */
    0x15, 0x00,               /* PRINT R0                 0x0208 */
    0x06, 0x00, 0x01, 0x00,   /* SUBI R0, 1               0x020A */
    0x0D, 0x15, 0x02,         /* JZ   end(0x0215)         0x020E */
    0x14,                     /* YIELD                    0x0211 */
    0x0C, 0x08, 0x02,         /* JMP  loop(0x0208)        0x0212 */
    /* end @ 0x0215 */
    0xFF                      /* HLT                      0x0215 */
};

/* ═══════════════════════════════════════════════════════
   Debugger (step mode)
   ═══════════════════════════════════════════════════════ */
static void run_debugger(CPU *cpu) {
    char cmd[64];
    printf("\n╔══════════════════════════════════════════╗\n");
    printf("║         EduGDB — Toy CPU Debugger        ║\n");
    printf("╚══════════════════════════════════════════╝\n");
    printf("Commands: [s]tep  [r]un  [d]ump  [m <addr>]  [q]uit\n\n");

    while (1) {
        printf("(gdb) ");
        fflush(stdout);
        if (!fgets(cmd, sizeof(cmd), stdin)) break;

        if (cmd[0] == 's') {
            /* single step */
            printf("  → PC=0x%04X  opcode=0x%02X\n",
                   cpu->regs.PC, mem_read8(&cpu->memory, cpu->regs.PC));
            int r = cpu_step(cpu);
            cpu_dump(cpu, stdout);
            if (r == 1) { printf("  [HALTED]\n"); break; }
            if (r <  0) { printf("  [CPU ERROR]\n"); break; }

        } else if (cmd[0] == 'r') {
            /* run until halt/yield */
            printf("  Running...\n");
            int r = 0;
            while (r == 0 && !cpu->yielded)
                r = cpu_step(cpu);
            cpu_dump(cpu, stdout);
            if (cpu->halted)  printf("  [HALTED]\n");
            if (cpu->yielded) printf("  [YIELD]\n");

        } else if (cmd[0] == 'd') {
            cpu_dump(cpu, stdout);

        } else if (cmd[0] == 'm') {
            uint16_t addr = 0;
            sscanf(cmd+1, "%hx", &addr);
            printf("  mem[0x%04X..0x%04X]:\n  ", addr, (uint16_t)(addr+15));
            for (int i = 0; i < 16; i++)
                printf("%02X ", mem_read8(&cpu->memory, (uint16_t)(addr+i)));
            printf("\n");

        } else if (cmd[0] == 'q') {
            break;
        } else {
            printf("  Unknown command. Try: s r d m <addr> q\n");
        }
    }
}

/* ═══════════════════════════════════════════════════════
   main
   ═══════════════════════════════════════════════════════ */
int main(int argc, char *argv[]) {
    CPU cpu;
    OS  os;

    cpu_init(&cpu);
    os_init(&os, &cpu);

    int debug_mode = (argc > 1 && strcmp(argv[1], "--debug") == 0);

    if (debug_mode) {
        /* load Task A into address 0 and debug it */
        printf("[EduGDB] Debug mode: loading Task A\n");
        cpu_load_program(&cpu, TASK_A, sizeof(TASK_A), 0x0000);
        cpu.regs.PC = 0x0000;
        cpu.regs.SP = 0xBFFE;
        run_debugger(&cpu);
    } else {
        /* OS mode: 3 tasks, cooperative scheduler */
        printf("[EduGDB] OS mode: launching 3 tasks\n\n");

        os_create_task(&os, "CountUp",    TASK_A, sizeof(TASK_A), 0x0000);
        os_create_task(&os, "Adder",      TASK_B, sizeof(TASK_B), 0x0100);
        os_create_task(&os, "CountDown",  TASK_C, sizeof(TASK_C), 0x0200);

        /* run OS: each task gets up to 20 instructions per quantum */
        os_run(&os, 20);
    }

    return 0;
}
