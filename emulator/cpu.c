#include "cpu.h"
#include <string.h>
#include <stdio.h>

/* ── helpers (delegate to memory.c) ──────────────────── */
static uint8_t  fetch8 (CPU *cpu) { return mem_read8 (&cpu->memory, cpu->regs.PC++); }
static uint16_t fetch16(CPU *cpu) {
    uint16_t v = mem_read16(&cpu->memory, cpu->regs.PC);
    cpu->regs.PC += 2;
    return v;
}

/* ── init / reset ────────────────────────────────────── */
void cpu_init(CPU *cpu) {
    memset(cpu, 0, sizeof(CPU));
    cpu->regs.SP = MEM_SIZE - 2;   /* stack grows down */
}

void cpu_reset(CPU *cpu) {
    cpu->regs.PC  = 0;
    cpu->regs.SP  = MEM_SIZE - 2;
    cpu->regs.FLAGS = 0;
    for (int i = 0; i < NUM_REGS; i++) cpu->regs.R[i] = 0;
    cpu->halted  = 0;
    cpu->yielded = 0;
    cpu->cycles  = 0;
}

void cpu_load_program(CPU *cpu, const uint8_t *prog, uint16_t size, uint16_t load_addr) {
    mem_load(&cpu->memory, prog, size, load_addr);
}

/* ── dump ────────────────────────────────────────────── */
void cpu_dump(const CPU *cpu, FILE *out) {
    fprintf(out, "  PC=0x%04X  SP=0x%04X  FLAGS=%s%s  Cycles=%u\n",
            cpu->regs.PC, cpu->regs.SP,
            (cpu->regs.FLAGS & FLAG_ZF) ? "Z" : "-",
            (cpu->regs.FLAGS & FLAG_SF) ? "S" : "-",
            cpu->cycles);
    fprintf(out, "  R0=0x%04X  R1=0x%04X  R2=0x%04X  R3=0x%04X\n",
            cpu->regs.R[0], cpu->regs.R[1], cpu->regs.R[2], cpu->regs.R[3]);
}

/* ── execute one instruction ─────────────────────────── */
int cpu_step(CPU *cpu) {
    if (cpu->halted) return 1;
    cpu->yielded = 0;

    uint8_t opcode = fetch8(cpu);
    uint8_t rd, rs;
    uint16_t addr, imm;

    switch ((Opcode)opcode) {

    case OP_NOP:
        break;

    case OP_MOV:
        rd = fetch8(cpu); rs = fetch8(cpu);
        cpu->regs.R[rd & 3] = cpu->regs.R[rs & 3];
        break;

    case OP_MOVI:
        rd  = fetch8(cpu);
        imm = fetch16(cpu);
        cpu->regs.R[rd & 3] = imm;
        break;

    case OP_ADD:
        rd = fetch8(cpu); rs = fetch8(cpu);
        { uint16_t r = cpu->regs.R[rd&3] + cpu->regs.R[rs&3];
          cpu_set_flags(cpu, r, (int16_t)r);
          cpu->regs.R[rd&3] = r; }
        break;

    case OP_ADDI:
        rd  = fetch8(cpu);
        imm = fetch16(cpu);
        { uint16_t r = cpu->regs.R[rd&3] + imm;
          cpu_set_flags(cpu, r, (int16_t)r);
          cpu->regs.R[rd&3] = r; }
        break;

    case OP_SUB:
        rd = fetch8(cpu); rs = fetch8(cpu);
        { uint16_t r = cpu->regs.R[rd&3] - cpu->regs.R[rs&3];
          cpu_set_flags(cpu, r, (int16_t)r);
          cpu->regs.R[rd&3] = r; }
        break;

    case OP_SUBI:
        rd  = fetch8(cpu);
        imm = fetch16(cpu);
        { uint16_t r = cpu->regs.R[rd&3] - imm;
          cpu_set_flags(cpu, r, (int16_t)r);
          cpu->regs.R[rd&3] = r; }
        break;

    case OP_MUL:
        rd = fetch8(cpu); rs = fetch8(cpu);
        { uint16_t r = cpu->regs.R[rd&3] * cpu->regs.R[rs&3];
          cpu_set_flags(cpu, r, (int16_t)r);
          cpu->regs.R[rd&3] = r; }
        break;

    case OP_AND:
        rd = fetch8(cpu); rs = fetch8(cpu);
        { uint16_t r = cpu->regs.R[rd&3] & cpu->regs.R[rs&3];
          cpu_set_flags(cpu, r, (int16_t)r);
          cpu->regs.R[rd&3] = r; }
        break;

    case OP_OR:
        rd = fetch8(cpu); rs = fetch8(cpu);
        { uint16_t r = cpu->regs.R[rd&3] | cpu->regs.R[rs&3];
          cpu_set_flags(cpu, r, (int16_t)r);
          cpu->regs.R[rd&3] = r; }
        break;

    case OP_XOR:
        rd = fetch8(cpu); rs = fetch8(cpu);
        { uint16_t r = cpu->regs.R[rd&3] ^ cpu->regs.R[rs&3];
          cpu_set_flags(cpu, r, (int16_t)r);
          cpu->regs.R[rd&3] = r; }
        break;

    case OP_CMP:
        rd = fetch8(cpu); rs = fetch8(cpu);
        { uint16_t r = cpu->regs.R[rd&3] - cpu->regs.R[rs&3];
          cpu_set_flags(cpu, r, (int16_t)r); }
        break;

    case OP_JMP:
        addr = fetch16(cpu);
        cpu->regs.PC = addr;
        break;

    case OP_JZ:
        addr = fetch16(cpu);
        if (cpu->regs.FLAGS & FLAG_ZF) cpu->regs.PC = addr;
        break;

    case OP_JNZ:
        addr = fetch16(cpu);
        if (!(cpu->regs.FLAGS & FLAG_ZF)) cpu->regs.PC = addr;
        break;

    case OP_JS:
        addr = fetch16(cpu);
        if (cpu->regs.FLAGS & FLAG_SF) cpu->regs.PC = addr;
        break;

    case OP_PUSH:
        rs = fetch8(cpu);
        cpu->regs.SP -= 2;
        mem_write16(&cpu->memory, cpu->regs.SP, cpu->regs.R[rs&3]);
        break;

    case OP_POP:
        rd = fetch8(cpu);
        cpu->regs.R[rd&3] = mem_read16(&cpu->memory, cpu->regs.SP);
        cpu->regs.SP += 2;
        break;

    case OP_LOAD:
        rd   = fetch8(cpu);
        addr = fetch16(cpu);
        cpu->regs.R[rd&3] = mem_read16(&cpu->memory, addr);
        break;

    case OP_STORE:
        addr = fetch16(cpu);
        rs   = fetch8(cpu);
        mem_write16(&cpu->memory, addr, cpu->regs.R[rs&3]);
        break;

    case OP_YIELD:
        cpu->yielded = 1;
        break;

    case OP_PRINT:
        rs = fetch8(cpu);
        printf("[SYSCALL] R%d = %u (0x%04X)\n",
               rs&3, cpu->regs.R[rs&3], cpu->regs.R[rs&3]);
        break;

    case OP_HLT:
        cpu->halted = 1;
        return 1;

    default:
        fprintf(stderr, "[CPU ERROR] Unknown opcode 0x%02X at PC=0x%04X\n",
                opcode, (uint16_t)(cpu->regs.PC - 1));
        return -1;
    }

    cpu->cycles++;
    return 0;
}
