/*
 * ABN OS - kernel panic.
 *
 * A panic is terminal: interrupts are disabled, the reason is written to
 * every log sink, and the CPU is halted. Execution never resumes.
 */
#ifndef KERNEL_PANIC_H
#define KERNEL_PANIC_H

#include <abn/types.h>

__attribute__((noreturn)) void abn_panic(const char *reason);
__attribute__((noreturn)) void abn_panic_at(const char *reason, const char *file, uint32_t line);

#define ABN_PANIC(reason) abn_panic_at((reason), __FILE__, __LINE__)

#define ABN_ASSERT(expr)                                        \
    do {                                                        \
        if (!(expr)) {                                          \
            abn_panic_at("assertion failed: " #expr,            \
                         __FILE__, __LINE__);                   \
        }                                                       \
    } while (0)

#endif /* KERNEL_PANIC_H */
