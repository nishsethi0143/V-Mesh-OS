#ifndef IDT_H
#define IDT_H

#include <stdint.h>

// A single interrupt gate descriptor
struct IDTEntry {
    uint16_t base_low;  // Lower 16 bits of the handler address
    uint16_t sel;       // Kernel segment selector (0x08)
    uint8_t  always0;   // Reserved, must be 0
    uint8_t  flags;     // Type and attributes (0x8E for 32-bit interrupt)
    uint16_t base_high; // Upper 16 bits of the handler address
} __attribute__((packed));

// Pointer to the IDT array for the 'lidt' instruction
struct IDTPtr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

class IDT {
public:
    static void init();
    static void set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags);
};

#endif