[GLOBAL idt_load]    ; Allows C++ to see this function

idt_load:
    mov eax, [esp + 4]  ; Get the pointer to idt_ptr from the stack
    lidt [eax]          ; Load IDT (Interrupt Descriptor Table)
    ret                 ; Return to C++

section .note.GNU-stack noalloc noexec nowrite progbits