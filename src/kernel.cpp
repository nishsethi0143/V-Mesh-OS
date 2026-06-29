#include <stddef.h>
#include <stdint.h>
#include "cpu/gdt.h"
#include "cpu/idt.h"
#include "cpu/isr.h"
static const uint32_t MULTIBOOT_MAGIC = 0x2BADB002;

struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t mmap_length;
    uint32_t mmap_addr;
};

// Hardware constants
static const size_t VGA_WIDTH = 80;
static const size_t VGA_HEIGHT = 25;

enum vga_color {
    VGA_COLOR_BLACK = 0,
    VGA_COLOR_LIGHT_GREEN = 10,
    VGA_COLOR_WHITE = 15,
};

static inline void outb(uint16_t port, uint8_t val) {
    asm volatile ( "outb %0, %1" : : "a"(val), "Nd"(port) );
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile ( "inb %1, %0" : "=a"(ret) : "Nd"(port) );
    return ret;
}

static inline void io_wait() {
    // Port 0x80 is unused; writing here provides a tiny delay on old hardware.
    asm volatile ( "outb %%al, $0x80" : : "a"(0) );
}

void pic_remap() {
    uint8_t m1 = inb(0x21);
    uint8_t m2 = inb(0xA1);

    outb(0x20, 0x11);
    io_wait();
    outb(0xA0, 0x11);
    io_wait();

    outb(0x21, 0x20);
    io_wait();
    outb(0xA1, 0x28);
    io_wait();

    outb(0x21, 0x04);
    io_wait();
    outb(0xA1, 0x02);
    io_wait();

    outb(0x21, 0x01);
    io_wait();
    outb(0xA1, 0x01);
    io_wait();

    // Restore previous masks so we do not change existing IRQ masking policy.
    outb(0x21, m1);
    outb(0xA1, m2);
}

static inline void pic_send_eoi(uint8_t irq_vector) {
    // If this came from the slave PIC (IRQs 8-15 => vectors 40-47), ack slave first.
    if (irq_vector >= 40) {
        outb(0xA0, 0x20);
    }
    outb(0x20, 0x20);
}

class Terminal {
private:
    static inline void outb(uint16_t port, uint8_t val) {
        asm volatile ( "outb %0, %1" : : "a"(val), "Nd"(port) );
}
public:
    size_t row;
    size_t column;
    uint8_t color;
    uint16_t* buffer;

    Terminal() {
        row = 0;
        column = 0;
        color = (VGA_COLOR_BLACK << 4) | VGA_COLOR_LIGHT_GREEN;
        buffer = (uint16_t*) 0xB8000;
        clear();
    }

    void clear() {
        for (size_t y = 0; y < VGA_HEIGHT; y++) {
            for (size_t x = 0; x < VGA_WIDTH; x++) {
                const size_t index = y * VGA_WIDTH + x;
                buffer[index] = (uint16_t) ' ' | (uint16_t) color << 8;
            }
        }
    }

    void update_cursor() {
        uint16_t pos = row * VGA_WIDTH + column;

        outb(0x3D4, 0x0F);
        outb(0x3D5, (uint8_t) (pos & 0xFF));
        outb(0x3D4, 0x0E);
        outb(0x3D5, (uint8_t) ((pos >> 8) & 0xFF));
}

    void scroll() {
        // 1. Move rows 1 through 24 up to rows 0 through 23
        for (size_t y = 0; y < VGA_HEIGHT - 1; y++) {
            for (size_t x = 0; x < VGA_WIDTH; x++) {
                const size_t current_index = y * VGA_WIDTH + x;
                const size_t next_row_index = (y + 1) * VGA_WIDTH + x;
                buffer[current_index] = buffer[next_row_index];
            }
        }

        // 2. Clear the very last line (row 24)
        const size_t last_row_start = (VGA_HEIGHT - 1) * VGA_WIDTH;
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            buffer[last_row_start + x] = (uint16_t) ' ' | (uint16_t) color << 8;
        }
    }

    void put_char(char c) {
        if (c == '\n') {
            column = 0;
            row++;
        } else {
            const size_t index = row * VGA_WIDTH + column;
            buffer[index] = (uint16_t) c | (uint16_t) color << 8;
            if (++column == VGA_WIDTH) {
                column = 0;
                row++;
            }
        }

        // NEW Day 5 Logic:
        if (row >= VGA_HEIGHT) {
            scroll();
            row = VGA_HEIGHT - 1; // Stay on the last line
        }

        update_cursor();
    }

    void write(const char* data) {
        for (size_t i = 0; data[i] != '\0'; i++)
            put_char(data[i]);
    }

    void print(const char* data) {
        write(data);
    }

    void print_number(uint32_t num) {
        if (num == 0) {
            put_char('0');
            return;
        }

        char digits[10];
        int count = 0;

        while (num > 0) {
            digits[count++] = (char)('0' + (num % 10));
            num /= 10;
        }

        while (count > 0) {
            put_char(digits[--count]);
        }
    }
};

// Helper to read the Data Segment (DS) register
uint16_t get_ds_register() {
    uint16_t ds;
    asm volatile("mov %%ds, %0" : "=r"(ds));
    return ds;
}

static const char* exception_messages[] = {
    "Division By Zero",
    "Debug",
    "Non Maskable Interrupt",
    "Breakpoint",
    "Into Detected Overflow",
    "Out of Bounds",
    "Invalid Opcode",
    "No Coprocessor",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Bad TSS",
    "Segment Not Present",
    "Stack Fault",
    "General Protection Fault",
    "Page Fault",
    "Unknown Interrupt",
    "Coprocessor Fault",
    "Alignment Check",
    "Machine Check",
    "Reserved", "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved"
};

extern "C" void kernel_main(multiboot_info* mb_info, unsigned int magic) {
    Terminal terminal;
    
    GDT::init();
    terminal.print("GDT Loaded...\n");

    // NEW: Initialize the IDT
    IDT::init();
    terminal.print("IDT Initialized...\n");

    terminal.print("Kernel initialized successfully.\n");
    terminal.print("System is idle.\n");

    for (;;) {
        asm volatile("hlt");
    }
}

extern "C" void isr_handler(registers regs) {
    if (regs.int_no >= 32 && regs.int_no <= 47) {
        pic_send_eoi((uint8_t)regs.int_no);
        return;
    }

    Terminal terminal;
    terminal.print("\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    terminal.print("KERNEL PANIC: ");
    if (regs.int_no < 32) {
        terminal.print(exception_messages[regs.int_no]);
    } else {
        terminal.print("Unknown Exception");
    }
    terminal.print(" (");
    terminal.print_number(regs.int_no);
    terminal.print(")");
    terminal.print("\nError Code: ");
    terminal.print_number(regs.err_code);
    terminal.print("\nHALTING SYSTEM.\n");
    terminal.print("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");

    for (;;) {
        asm volatile("hlt");
    }
}
