; ABN OS - interrupt service routine stubs (x86_64).
;
; One stub per IDT vector. Each stub normalizes the stack into the layout
; described by abn_interrupt_frame_t (include/kernel/interrupts.h):
;
;   low address                                            high address
;   r15 r14 r13 r12 r11 r10 r9 r8 rbp rdi rsi rdx rcx rbx rax
;   vector error_code | rip cs rflags rsp ss (pushed by the CPU)
;
; Vectors 8, 10, 11, 12, 13, 14, 17, 21, 29 and 30 are pushed with an error
; code by the CPU (AMD64 manual vol. 2, table 8-1); every other vector gets a
; dummy zero so the frame layout is uniform.

bits 64

extern abn_interrupt_dispatch

section .text

%macro PUSH_GENERAL_REGISTERS 0
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
%endmacro

%macro POP_GENERAL_REGISTERS 0
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
%endmacro

abn_isr_common:
    PUSH_GENERAL_REGISTERS
    cld                         ; the System V ABI requires DF clear
    mov rdi, rsp                ; first argument: pointer to the frame
    call abn_interrupt_dispatch
    POP_GENERAL_REGISTERS
    add rsp, 16                 ; discard vector and error code
    iretq

%macro ISR_NO_ERROR_CODE 1
abn_isr_stub_%1:
    push qword 0                ; dummy error code
    push qword %1               ; vector
    jmp abn_isr_common
%endmacro

%macro ISR_WITH_ERROR_CODE 1
abn_isr_stub_%1:
    push qword %1               ; vector (error code already on the stack)
    jmp abn_isr_common
%endmacro

%assign vector 0
%rep 256
    %if vector == 8 || vector == 10 || vector == 11 || vector == 12 || vector == 13 || vector == 14 || vector == 17 || vector == 21 || vector == 29 || vector == 30
        ISR_WITH_ERROR_CODE vector
    %else
        ISR_NO_ERROR_CODE vector
    %endif
    %assign vector vector + 1
%endrep

section .rodata

global abn_isr_stub_table
abn_isr_stub_table:
%assign vector 0
%rep 256
    dq abn_isr_stub_%+vector
    %assign vector vector + 1
%endrep

section .note.GNU-stack noalloc noexec nowrite progbits
