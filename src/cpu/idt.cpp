#include "idt.h"

extern void pic_remap();

// Declare all 32 ISR stubs from assembly
extern "C" {
    void isr0();  void isr1();  void isr2();  void isr3();
    void isr4();  void isr5();  void isr6();  void isr7();
    void isr8();  void isr9();  void isr10(); void isr11();
    void isr12(); void isr13(); void isr14(); void isr15();
    void isr16(); void isr17(); void isr18(); void isr19();
    void isr20(); void isr21(); void isr22(); void isr23();
    void isr24(); void isr25(); void isr26(); void isr27();
    void isr28(); void isr29(); void isr30(); void isr31();
    void isr32(); void isr33(); void isr34(); void isr35();
    void isr36(); void isr37(); void isr38(); void isr39();
    void isr40(); void isr41(); void isr42(); void isr43();
    void isr44(); void isr45(); void isr46(); void isr47();
}

IDTEntry idt_entries[256];
IDTPtr idt_ptr;

// The assembly function we'll write later to load the IDT
extern "C" void idt_load(uint32_t);

void IDT::set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt_entries[num].base_low = base & 0xFFFF;
    idt_entries[num].base_high = (base >> 16) & 0xFFFF;

    idt_entries[num].sel     = sel;
    idt_entries[num].always0 = 0;
    // 0x8E = 10001110 (Present, Ring 0, Lower bits 01110 for 32-bit Interrupt Gate)
    idt_entries[num].flags   = flags; 
}

void IDT::init() {
    idt_ptr.limit = (sizeof(IDTEntry) * 256) - 1;
    idt_ptr.base  = (uint32_t)&idt_entries;

    for(int i = 0; i < 256; i++) set_gate(i, 0, 0, 0);

    // Map the stubs
    set_gate(0, (uint32_t)isr0, 0x08, 0x8E);
    set_gate(1, (uint32_t)isr1, 0x08, 0x8E);
    set_gate(2, (uint32_t)isr2, 0x08, 0x8E);
    set_gate(3, (uint32_t)isr3, 0x08, 0x8E);
    set_gate(4, (uint32_t)isr4, 0x08, 0x8E);
    set_gate(5, (uint32_t)isr5, 0x08, 0x8E);
    set_gate(6, (uint32_t)isr6, 0x08, 0x8E);
    set_gate(7, (uint32_t)isr7, 0x08, 0x8E);
    set_gate(8, (uint32_t)isr8, 0x08, 0x8E);
    set_gate(9, (uint32_t)isr9, 0x08, 0x8E);
    set_gate(10, (uint32_t)isr10, 0x08, 0x8E);
    set_gate(11, (uint32_t)isr11, 0x08, 0x8E);
    set_gate(12, (uint32_t)isr12, 0x08, 0x8E);
    set_gate(13, (uint32_t)isr13, 0x08, 0x8E);
    set_gate(14, (uint32_t)isr14, 0x08, 0x8E);
    set_gate(15, (uint32_t)isr15, 0x08, 0x8E);
    set_gate(16, (uint32_t)isr16, 0x08, 0x8E);
    set_gate(17, (uint32_t)isr17, 0x08, 0x8E);
    set_gate(18, (uint32_t)isr18, 0x08, 0x8E);
    set_gate(19, (uint32_t)isr19, 0x08, 0x8E);
    set_gate(20, (uint32_t)isr20, 0x08, 0x8E);
    set_gate(21, (uint32_t)isr21, 0x08, 0x8E);
    set_gate(22, (uint32_t)isr22, 0x08, 0x8E);
    set_gate(23, (uint32_t)isr23, 0x08, 0x8E);
    set_gate(24, (uint32_t)isr24, 0x08, 0x8E);
    set_gate(25, (uint32_t)isr25, 0x08, 0x8E);
    set_gate(26, (uint32_t)isr26, 0x08, 0x8E);
    set_gate(27, (uint32_t)isr27, 0x08, 0x8E);
    set_gate(28, (uint32_t)isr28, 0x08, 0x8E);
    set_gate(29, (uint32_t)isr29, 0x08, 0x8E);
    set_gate(30, (uint32_t)isr30, 0x08, 0x8E);
    set_gate(31, (uint32_t)isr31, 0x08, 0x8E);
    set_gate(32, (uint32_t)isr32, 0x08, 0x8E);
    set_gate(33, (uint32_t)isr33, 0x08, 0x8E);
    set_gate(34, (uint32_t)isr34, 0x08, 0x8E);
    set_gate(35, (uint32_t)isr35, 0x08, 0x8E);
    set_gate(36, (uint32_t)isr36, 0x08, 0x8E);
    set_gate(37, (uint32_t)isr37, 0x08, 0x8E);
    set_gate(38, (uint32_t)isr38, 0x08, 0x8E);
    set_gate(39, (uint32_t)isr39, 0x08, 0x8E);
    set_gate(40, (uint32_t)isr40, 0x08, 0x8E);
    set_gate(41, (uint32_t)isr41, 0x08, 0x8E);
    set_gate(42, (uint32_t)isr42, 0x08, 0x8E);
    set_gate(43, (uint32_t)isr43, 0x08, 0x8E);
    set_gate(44, (uint32_t)isr44, 0x08, 0x8E);
    set_gate(45, (uint32_t)isr45, 0x08, 0x8E);
    set_gate(46, (uint32_t)isr46, 0x08, 0x8E);
    set_gate(47, (uint32_t)isr47, 0x08, 0x8E);

    // Shift PIC IRQ vectors to 32-47 so they don't overlap CPU exceptions.
    pic_remap();
    
    idt_load((uint32_t)&idt_ptr);

    // Enable hardware interrupts after IDT is ready.
    asm volatile("sti");
}