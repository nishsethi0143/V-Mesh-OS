#include "gdt.h"

extern "C" void gdt_flush(uint32_t gdt_ptr_address);

static GDTEntry gdt_entries[5];
static GDTPtr gdt_ptr;

void GDT::set_gate(int32_t num, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
    gdt_entries[num].base_low = (base & 0xFFFF);
    gdt_entries[num].base_middle = (base >> 16) & 0xFF;
    gdt_entries[num].base_high = (base >> 24) & 0xFF;

    gdt_entries[num].limit_low = (limit & 0xFFFF);
    gdt_entries[num].granularity = (limit >> 16) & 0x0F;

    gdt_entries[num].granularity |= gran & 0xF0;
    gdt_entries[num].access = access;
}

void GDT::init() {
    // The GDT pointer: limit is (size of table - 1)
    gdt_ptr.limit = (sizeof(GDTEntry) * 5) - 1;
    gdt_ptr.base  = (uint32_t)&gdt_entries;

    // 0x00: Null segment (Required by x86)
    set_gate(0, 0, 0, 0, 0);

    // 0x08: Kernel Code segment
    set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);

    // 0x10: Kernel Data segment
    set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);

    // 0x18: User Mode Code segment (Ring 3)
    set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);

    // 0x20: User Mode Data segment (Ring 3)
    set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);

    // Tell the CPU to use this new table
    gdt_flush((uint32_t)&gdt_ptr);
}
