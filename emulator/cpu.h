#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdio.h>
#include "memory.h"

/* ─── Registers ──────────────────────────────────────── */
#define NUM_REGS  4           /* R0 – R3                   */

typedef struct {
    uint16_t R[NUM_REGS];     /* general purpose           */
    uint16_t PC;              /* program counter           */
    uint16_t SP;              /* stack pointer             */
    uint8_t  FLAGS;           /* ZF=bit0, SF=bit1          */
} Registers;

#define FLAG_ZF  0x01
#define FLAG_SF  0x02

/* ─── Opcodes ────────────────────────────────────────── */
typedef enum {
    OP_NOP   = 0x00,
    OP_MOV   = 0x01,   /* MOV  Rd, Rs         */
    OP_MOVI  = 0x02,   /* MOVI Rd, imm16      */
    OP_ADD   = 0x03,   /* ADD  Rd, Rs         */
    OP_ADDI  = 0x04,   /* ADDI Rd, imm16      */
    OP_SUB   = 0x05,   /* SUB  Rd, Rs         */
    OP_SUBI  = 0x06,   /* SUBI Rd, imm16      */
    OP_MUL   = 0x07,   /* MUL  Rd, Rs         */
    OP_AND   = 0x08,   /* AND  Rd, Rs         */
    OP_OR    = 0x09,   /* OR   Rd, Rs         */
    OP_XOR   = 0x0A,   /* XOR  Rd, Rs         */
    OP_CMP   = 0x0B,   /* CMP  Ra, Rb  (sets FLAGS) */
    OP_JMP   = 0x0C,   /* JMP  addr16         */
    OP_JZ    = 0x0D,   /* JZ   addr16         */
    OP_JNZ   = 0x0E,   /* JNZ  addr16         */
    OP_JS    = 0x0F,   /* JS   addr16 (sign)  */
    OP_PUSH  = 0x10,   /* PUSH Rs             */
    OP_POP   = 0x11,   /* POP  Rd             */
    OP_LOAD  = 0x12,   /* LOAD Rd, [addr16]   */
    OP_STORE = 0x13,   /* STORE [addr16], Rs  */
    OP_YIELD = 0x14,   /* YIELD  (OS trap)    */
    OP_PRINT = 0x15,   /* PRINT Rs  (syscall: print reg) */
    OP_HLT   = 0xFF,   /* HLT                 */
} Opcode;

/* ─── CPU state ──────────────────────────────────────── */
typedef struct {
    Registers regs;
    Memory    memory;
    int       halted;
    int       yielded;          /* set when YIELD executed  */
    uint32_t  cycles;
} CPU;

/* ─── API ────────────────────────────────────────────── */
void     cpu_init     (CPU *cpu);
void     cpu_reset    (CPU *cpu);
int      cpu_step     (CPU *cpu);   /* returns 0=ok,1=halt,-1=err */
void     cpu_dump     (const CPU *cpu, FILE *out);
void     cpu_load_program(CPU *cpu, const uint8_t *prog, uint16_t size, uint16_t load_addr);

/* helpers */
static inline void cpu_set_flags(CPU *cpu, uint16_t result, int16_t signed_result) {
    cpu->regs.FLAGS = 0;
    if (result == 0)        cpu->regs.FLAGS |= FLAG_ZF;
    if (signed_result < 0)  cpu->regs.FLAGS |= FLAG_SF;
}

#endif /* CPU_H */
