/*
 * ABN OS - x86_64 Interrupt Descriptor Table (256 gates).
 */
#ifndef ARCH_X86_64_IDT_H
#define ARCH_X86_64_IDT_H

#include <abn/status.h>
#include <abn/types.h>

#define ABN_IDT_ENTRY_COUNT 256

/* Gate types from the AMD64 architecture manual, volume 2. */
#define ABN_IDT_TYPE_INTERRUPT_GATE 0x0E
#define ABN_IDT_TYPE_TRAP_GATE      0x0F

abn_status_t abn_idt_initialize(void);
bool abn_idt_is_ready(void);

void abn_idt_set_gate(uint8_t vector, void (*handler)(void), uint8_t type, uint8_t dpl);

#endif /* ARCH_X86_64_IDT_H */
