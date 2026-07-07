#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stdio.h>

#define MEM_SIZE 65536   /* 64 KB flat address space */

typedef struct {
    uint8_t data[MEM_SIZE];
} Memory;

/* ─── API ────────────────────────────────────────────── */
void     mem_init     (Memory *mem);
uint8_t  mem_read8    (Memory *mem, uint16_t addr);
uint16_t mem_read16   (Memory *mem, uint16_t addr);
void     mem_write8   (Memory *mem, uint16_t addr, uint8_t  value);
void     mem_write16  (Memory *mem, uint16_t addr, uint16_t value);
void     mem_load     (Memory *mem, const uint8_t *data, uint16_t size, uint16_t addr);
void     mem_dump     (const Memory *mem, uint16_t start, uint16_t len, FILE *out);

#endif /* MEMORY_H */
