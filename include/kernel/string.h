/*
 * ABN OS - minimal freestanding string/memory helpers.
 *
 * The kernel never links against a host libc. GCC may still emit calls to
 * memcpy/memset/memmove/memcmp for struct assignments and array
 * initialization, so thin wrappers with those names are provided in
 * src/kernel/string.c; kernel code itself must use the abn_* names.
 */
#ifndef KERNEL_STRING_H
#define KERNEL_STRING_H

#include <abn/types.h>

void *abn_memset(void *dest, int value, size_t count);
void *abn_memcpy(void *dest, const void *src, size_t count);
void *abn_memmove(void *dest, const void *src, size_t count);
int abn_memcmp(const void *a, const void *b, size_t count);
size_t abn_strlen(const char *s);
int abn_strcmp(const char *a, const char *b);

/*
 * Format an unsigned value into buf. Returns the number of characters
 * written (excluding the NUL terminator). buf_size includes the terminator.
 */
size_t abn_utoa_dec(uint64_t value, char *buf, size_t buf_size);
size_t abn_utoa_hex(uint64_t value, char *buf, size_t buf_size, size_t min_digits);

#endif /* KERNEL_STRING_H */
