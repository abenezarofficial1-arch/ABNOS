/*
 * ABN OS - x86_64 port I/O primitives.
 *
 * These are the only functions in the tree allowed to execute in/out.
 */
#ifndef ARCH_X86_64_IO_H
#define ARCH_X86_64_IO_H

#include <abn/types.h>

static inline void abn_outb(uint16_t port, uint8_t value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port) : "memory");
}

static inline uint8_t abn_inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port) : "memory");
    return value;
}

static inline void abn_outw(uint16_t port, uint16_t value)
{
    __asm__ volatile("outw %0, %1" : : "a"(value), "Nd"(port) : "memory");
}

static inline uint16_t abn_inw(uint16_t port)
{
    uint16_t value;
    __asm__ volatile("inw %1, %0" : "=a"(value) : "Nd"(port) : "memory");
    return value;
}

/*
 * Write to an unused port to give slow legacy hardware (PIC, PIT) time to
 * settle between accesses. 0x80 is the POST diagnostic port and is safe.
 */
#define ABN_IO_WAIT_PORT 0x80

static inline void abn_io_wait(void)
{
    abn_outb(ABN_IO_WAIT_PORT, 0);
}

#endif /* ARCH_X86_64_IO_H */
