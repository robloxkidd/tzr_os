MBALIGN  equ  1 << 0
MEMINFO  equ  1 << 1
VIDINFO  equ  1 << 2
FLAGS    equ  MBALIGN | MEMINFO | VIDINFO
MAGIC    equ  0x1BADB002
CHECKSUM equ -(MAGIC + FLAGS)

section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM
    dd 0, 0, 0, 0, 0
    dd 0
    dd 1024
    dd 768
    dd 32

section .bss
align 16
stack_bottom:
resb 16384
stack_top:

section .text
global _start:function (_start.end - _start)
_start:
    mov esp, stack_top
    push ebx
    extern kernel_main
    call kernel_main
    cli
.hang:
    hlt
    jmp .hang
.end:

global load_idt
load_idt:
    mov eax, [esp + 4]
    lidt [eax]
    sti
    ret

global irq0_handler
extern timer_tick
irq0_handler:
    pushad
    call timer_tick
    mov al, 0x20
    out 0x20, al
    popad
    iret
