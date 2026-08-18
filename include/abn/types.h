/*
 * ABN OS - fundamental kernel types.
 *
 * The kernel is freestanding: the only host headers allowed are the
 * compiler-provided freestanding ones (stdint.h, stddef.h, stdbool.h,
 * stdarg.h). Nothing from the host libc may be used.
 */
#ifndef ABN_TYPES_H
#define ABN_TYPES_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint64_t abn_phys_addr_t; /* physical address */
typedef uint64_t abn_virt_addr_t; /* virtual address */

#endif /* ABN_TYPES_H */
