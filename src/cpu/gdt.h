#ifndef GDT_H
#define GDT_H

#include <stdint.h>

// This structure defines a GDT entry.
struct GDTEntry {
    uint16_t limit_low;     // Lower 16 bits of the limit
    uint16_t base_low;      // Lower 16 bits of the base
    uint8_t  base_middle;   // Next 8 bits of the base
    uint8_t  access;        // Access flags (is it code? data? user?)
    uint8_t  granularity;   // Limit high and flags (is it 4KB or 1B blocks?)
    uint8_t  base_high;     // Last 8 bits of the base
} __attribute__((packed));

// This structure is what the 'lgdt' assembly instruction actually points to.
struct GDTPtr {
    uint16_t limit;         // The size of the GDT minus 1
    uint32_t base;          // The address of the first GDTEntry
} __attribute__((packed));

class GDT {
public:
    static void init();
private:
    static void set_gate(int32_t num, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran);
};

#endif