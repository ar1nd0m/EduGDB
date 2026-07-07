#include "memory.h"
#include <string.h>

void mem_init(Memory *mem) {
    memset(mem->data, 0, MEM_SIZE);
}

uint8_t mem_read8(Memory *mem, uint16_t addr) {
    return mem->data[addr];
}

uint16_t mem_read16(Memory *mem, uint16_t addr) {
    return (uint16_t)(mem->data[addr] | (mem->data[(uint16_t)(addr + 1)] << 8));
}

void mem_write8(Memory *mem, uint16_t addr, uint8_t value) {
    mem->data[addr] = value;
}

void mem_write16(Memory *mem, uint16_t addr, uint16_t value) {
    mem->data[addr]               = (uint8_t)(value & 0xFF);
    mem->data[(uint16_t)(addr+1)] = (uint8_t)(value >> 8);
}

void mem_load(Memory *mem, const uint8_t *data, uint16_t size, uint16_t addr) {
    memcpy(&mem->data[addr], data, size);
}

void mem_dump(const Memory *mem, uint16_t start, uint16_t len, FILE *out) {
    for (uint16_t i = 0; i < len; i++) {
        if (i % 16 == 0) fprintf(out, "  0x%04X: ", (uint16_t)(start + i));
        fprintf(out, "%02X ", mem->data[(uint16_t)(start + i)]);
        if (i % 16 == 15) fprintf(out, "\n");
    }
    fprintf(out, "\n");
}
