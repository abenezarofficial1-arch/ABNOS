/*
 * ABN OS - kernel core.
 */
#ifndef KERNEL_KERNEL_H
#define KERNEL_KERNEL_H

#include <abn/status.h>
#include <abn/types.h>

/* Kernel entry point, called by the bootloader (see linker.ld ENTRY). */
void abn_kernel_main(void);

/* Halts this CPU forever with interrupts disabled. */
__attribute__((noreturn)) void abn_halt_forever(void);

#endif /* KERNEL_KERNEL_H */
