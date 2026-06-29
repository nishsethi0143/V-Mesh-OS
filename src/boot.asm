; First time code
; Multiboot constants
MAGIC    equ 0x1BADB002
FLAGS    equ 0x0
CHECKSUM equ -(MAGIC + FLAGS)

section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM

section .text
extern kernel_main
global _start

_start:
    ; Set up a stack (x86 stack grows downwards)
    mov esp, stack_top

    ; GRUB Multiboot contract:
    ;   eax = magic (0x2BADB002)
    ;   ebx = pointer to multiboot info structure
    ; cdecl pushes right-to-left: push arg2, then arg1
    push eax
    push ebx
    
    ; Call our C++ code
    call kernel_main

    ; Clean up arguments if kernel_main returns
    add esp, 8

    ; If kernel returns, halt the CPU
    cli
.hang:
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 16384 ; 16 KB stack
stack_top:
;First time code

section .note.GNU-stack noalloc noexec nowrite progbits