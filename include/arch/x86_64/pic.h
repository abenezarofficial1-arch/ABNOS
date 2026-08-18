/*
 * ABN OS - legacy 8259A Programmable Interrupt Controller.
 *
 * The PIC is remapped so that IRQ 0..15 arrive on vectors 32..47, keeping
 * vectors 0..31 free for CPU exceptions as required by the architecture.
 * A future version will move to the APIC; drivers must not depend on this
 * file, they use kernel/interrupts.h instead.
 */
#ifndef ARCH_X86_64_PIC_H
#define ARCH_X86_64_PIC_H

#include <abn/types.h>

#define ABN_PIC_IRQ_BASE_VECTOR 32

void abn_pic_remap(void);
void abn_pic_send_eoi(uint8_t irq_line);
void abn_pic_mask_irq(uint8_t irq_line);
void abn_pic_unmask_irq(uint8_t irq_line);
void abn_pic_mask_all(void);

#endif /* ARCH_X86_64_PIC_H */
