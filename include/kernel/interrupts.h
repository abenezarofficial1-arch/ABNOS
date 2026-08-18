/*
 * ABN OS - architecture independent interrupt dispatch.
 *
 * CPU exceptions, hardware IRQs and (future) software interrupts are kept
 * separate. Drivers register an IRQ handler by line number and never touch
 * the IDT or the interrupt controller themselves.
 */
#ifndef KERNEL_INTERRUPTS_H
#define KERNEL_INTERRUPTS_H

#include <abn/status.h>
#include <abn/types.h>

#define ABN_IRQ_COUNT 16

/* Register state pushed by the interrupt stubs; see src/arch/x86_64/boot/isr.asm. */
typedef struct {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vector;
    uint64_t error_code;
    /* Pushed by the CPU. */
    uint64_t rip, cs, rflags, rsp, ss;
} abn_interrupt_frame_t;

typedef void (*abn_irq_handler_fn)(abn_interrupt_frame_t *frame);

abn_status_t abn_interrupts_initialize(void);
bool abn_interrupts_are_ready(void);

abn_status_t abn_irq_register(uint8_t irq_line, abn_irq_handler_fn handler);
abn_status_t abn_irq_unregister(uint8_t irq_line);

void abn_interrupts_enable(void);
void abn_interrupts_disable(void);

/* Called from the assembly stubs; not intended for general use. */
void abn_interrupt_dispatch(abn_interrupt_frame_t *frame);

#endif /* KERNEL_INTERRUPTS_H */
