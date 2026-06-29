# Operating System (x86, Multiboot, C++)

Minimal 32-bit hobby OS kernel that boots with GRUB, sets up GDT and IDT, remaps the PIC, handles IRQ stubs, and renders text in VGA mode.

---

## Why This Project

This repo is built for learning core OS boot flow in small, understandable phases:
- Assembly entry (`_start`) and stack setup
- Linker-controlled memory layout
- Freestanding C++ kernel entry
- VGA text output without standard library
- Protected-mode descriptor setup (GDT)
- CPU exception stub wiring (IDT + ISR stubs)
- PIC remapping and hardware IRQ routing (32..47)
- IRQ acknowledgment (EOI) flow for stable interrupt delivery

---

## Project Layout

```text
Operating-System/
	build.sh
	linker.ld
	README.md
	Phase.md
	build/
	isodir/
		boot/
			grub/
	src/
		boot.asm
		kernel.cpp
		cpu/
			gdt.h
			gdt.cpp
			gdt_flush.asm
			idt.h
			idt.cpp
			idt_load.asm
			interrupts.asm
			isr.h
```

### File Roles

- `src/boot.asm`: Multiboot header + low-level CPU entry logic.
- `linker.ld`: Memory placement and section ordering.
- `src/kernel.cpp`: Freestanding kernel entry, VGA terminal output, panic handler.
- `src/cpu/gdt.*`: GDT descriptor definitions and load routine.
- `src/cpu/idt.*`: IDT entry setup and IDTR load routine.
- `src/cpu/interrupts.asm`: ISR/IRQ stubs (`isr0..isr47`) and common dispatch stub.
- `src/cpu/isr.h`: Register frame layout shared with C++ ISR handler.
- `build.sh`: Build and run pipeline (assemble, compile, link, ISO, QEMU).
- `Phase.md`: Deep chunked explanation (line-by-line: what + why).

---

## Build Pipeline

`build.sh` executes these stages:

1. Assemble boot code with NASM.
2. Compile kernel C++ as 32-bit freestanding object.
3. Link objects with `linker.ld` into `build/myos.bin`.
4. Create GRUB config and ISO (`myos.iso`).
5. Boot ISO in QEMU.

Core commands used:

```bash
nasm -f elf32 src/boot.asm -o build/boot.o
g++ -m32 -c src/kernel.cpp -o build/kernel.o -ffreestanding -O2 -fno-exceptions -fno-rtti -Isrc/cpu
g++ -m32 -c src/cpu/gdt.cpp -o build/gdt.o -ffreestanding -O2 -fno-exceptions -fno-rtti -Isrc/cpu
g++ -m32 -c src/cpu/idt.cpp -o build/idt.o -ffreestanding -O2 -fno-exceptions -fno-rtti -Isrc/cpu
ld -m elf_i386 -T linker.ld -o build/myos.bin build/boot.o build/kernel.o build/gdt.o build/gdt_flush.o build/idt.o build/interrupts.o build/idt_load.o
cp build/myos.bin isodir/boot/myos.bin
echo 'menuentry "Operating System" { multiboot /boot/myos.bin }' > isodir/boot/grub/grub.cfg
grub-mkrescue -o myos.iso isodir
qemu-system-i386 -cdrom myos.iso
```

---

## Requirements

- `bash`
- `nasm`
- `g++` (with 32-bit support)
- `ld` (binutils)
- `grub-mkrescue`
- `qemu-system-i386`

Windows note:
- Run via Git Bash or WSL with the full toolchain installed.

---

## Quick Start

From `Operating-System/`:

```bash
chmod +x build.sh
bash build.sh
```

If directories are missing on first run, create them once:

```bash
mkdir -p build isodir/boot/grub
```

---

## Current Boot Flow

1. GRUB loads kernel binary and jumps to `_start`.
2. `_start` initializes stack, passes Multiboot values (`eax`, `ebx`) to C++, and calls `kernel_main`.
3. `kernel_main` initializes GDT (`GDT::init()`) and IDT (`IDT::init()`).
4. `IDT::init()` installs gates for vectors `0..47` (`0..31` exceptions, `32..47` remapped IRQs).
5. `IDT::init()` remaps the PIC to offsets `0x20` and `0x28`, loads IDTR, then enables CPU interrupts (`sti`).
6. `interrupts.asm` routes all stubs through `isr_common_stub` into `isr_handler(registers regs)`.
7. `isr_handler` distinguishes paths:
	- Exceptions (`< 32`): panic output + halt.
	- Hardware IRQs (`32..47`): send EOI to PIC and return.
8. `kernel_main` prints init status and enters idle halt loop (`hlt`).

---

## Verification (2026-03-20)

Build and boot were verified with:

```bash
bash ./build.sh
```

Observed QEMU output confirms this phase is working:
- `GDT Loaded...`
- `IDT Initialized...`
- `Kernel initialized successfully.`
- `System is idle.`

Phase status:
- Phase 1 (Foundation): complete.
- CPU is now interrupt-enabled and ready for timer/keyboard driver work.

---

## Learning Path

Use `Phase.md` as your primary deep-dive document.

Recommended next implementations:
1. Add a dedicated IRQ dispatcher and route IRQ0/IRQ1 to specific handlers.
2. Program PIT frequency and display a tick heartbeat.
3. Add keyboard scancode decode path.
4. Begin controlled user-mode transition using Ring 3 segments.
