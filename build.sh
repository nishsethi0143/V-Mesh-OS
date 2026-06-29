#!/bin/bash
set -euo pipefail

RUN_QEMU=1
if [ "${1:-}" = "--no-run" ]; then
    RUN_QEMU=0
fi

# 1. Create build directory if it doesn't exist
mkdir -p build

# 2. Assemble the Bootloader and GDT/IDT Flush routines (Assembly)
nasm -f elf32 src/boot.asm -o build/boot.o
nasm -f elf32 src/cpu/gdt_flush.asm -o build/gdt_flush.o
nasm -f elf32 src/cpu/idt_load.asm -o build/idt_load.o
nasm -f elf32 src/cpu/interrupts.asm -o build/interrupts.o

# 3. Compile the Kernel and CPU source files (C++)
# The -Isrc/cpu flag allows you to #include "gdt.h" instead of #include "cpu/gdt.h"
g++ -m32 -c src/kernel.cpp -o build/kernel.o -ffreestanding -O2 -fno-exceptions -fno-rtti -Isrc/cpu
g++ -m32 -c src/cpu/gdt.cpp -o build/gdt.o -ffreestanding -O2 -fno-exceptions -fno-rtti -Isrc/cpu
g++ -m32 -c src/cpu/idt.cpp -o build/idt.o -ffreestanding -O2 -fno-exceptions -fno-rtti -Isrc/cpu

# 4. Link everything together using the linker script
# Make sure to include ALL .o files here
ld -m elf_i386 -T linker.ld -o build/myos.bin \
    build/boot.o \
    build/kernel.o \
    build/gdt.o \
    build/gdt_flush.o \
    build/idt.o \
    build/interrupts.o \
    build/idt_load.o

# 5. Check if myos.bin exists and create the ISO
if [ -f "build/myos.bin" ]; then
    mkdir -p isodir/boot/grub
    cp build/myos.bin isodir/boot/myos.bin
    cat > isodir/boot/grub/grub.cfg << 'EOF'
menuentry "Operating System" {
    multiboot /boot/myos.bin
}
EOF
    grub-mkrescue -o myos.iso isodir
    echo "Build Success: myos.iso created."

    if [ "$RUN_QEMU" = "1" ]; then
        echo "Launching QEMU..."
        qemu-system-i386 -cdrom "$(pwd)/myos.iso"
    else
        echo "Skipping QEMU launch (--no-run)."
    fi
else
    echo "Build Failed: myos.bin not found."
fi