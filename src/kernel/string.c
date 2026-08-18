/*
 * ABN OS - minimal freestanding string/memory routines.
 */
#include <kernel/string.h>

void *abn_memset(void *dest, int value, size_t count)
{
    uint8_t *bytes = (uint8_t *)dest;
    uint8_t fill = (uint8_t)value;
    for (size_t i = 0; i < count; i++) {
        bytes[i] = fill;
    }
    return dest;
}

void *abn_memcpy(void *dest, const void *src, size_t count)
{
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < count; i++) {
        d[i] = s[i];
    }
    return dest;
}

void *abn_memmove(void *dest, const void *src, size_t count)
{
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;

    if (d == s || count == 0) {
        return dest;
    }
    if (d < s) {
        for (size_t i = 0; i < count; i++) {
            d[i] = s[i];
        }
    } else {
        for (size_t i = count; i > 0; i--) {
            d[i - 1] = s[i - 1];
        }
    }
    return dest;
}

int abn_memcmp(const void *a, const void *b, size_t count)
{
    const uint8_t *pa = (const uint8_t *)a;
    const uint8_t *pb = (const uint8_t *)b;
    for (size_t i = 0; i < count; i++) {
        if (pa[i] != pb[i]) {
            return (int)pa[i] - (int)pb[i];
        }
    }
    return 0;
}

size_t abn_strlen(const char *s)
{
    size_t length = 0;
    if (s == NULL) {
        return 0;
    }
    while (s[length] != '\0') {
        length++;
    }
    return length;
}

int abn_strcmp(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (int)(uint8_t)*a - (int)(uint8_t)*b;
}

size_t abn_utoa_dec(uint64_t value, char *buf, size_t buf_size)
{
    char temp[21]; /* 2^64-1 is 20 digits plus terminator */
    size_t digits = 0;

    if (buf == NULL || buf_size == 0) {
        return 0;
    }

    if (value == 0) {
        temp[digits++] = '0';
    }
    while (value > 0 && digits < sizeof(temp)) {
        temp[digits++] = (char)('0' + (value % 10));
        value /= 10;
    }

    size_t written = 0;
    while (digits > 0 && written + 1 < buf_size) {
        buf[written++] = temp[--digits];
    }
    buf[written] = '\0';
    return written;
}

size_t abn_utoa_hex(uint64_t value, char *buf, size_t buf_size, size_t min_digits)
{
    static const char digits_table[] = "0123456789ABCDEF";
    char temp[17];
    size_t digits = 0;

    if (buf == NULL || buf_size == 0) {
        return 0;
    }
    if (min_digits > sizeof(temp)) {
        min_digits = sizeof(temp);
    }

    if (value == 0) {
        temp[digits++] = '0';
    }
    while (value > 0 && digits < sizeof(temp)) {
        temp[digits++] = digits_table[value & 0xF];
        value >>= 4;
    }
    while (digits < min_digits) {
        temp[digits++] = '0';
    }

    size_t written = 0;
    while (digits > 0 && written + 1 < buf_size) {
        buf[written++] = temp[--digits];
    }
    buf[written] = '\0';
    return written;
}

/*
 * GCC is allowed to emit calls to these four symbols even in a freestanding
 * build (struct copies, array initialization, ...), so they must exist.
 * Kernel code itself should call the abn_* versions.
 */
void *memset(void *dest, int value, size_t count);
void *memcpy(void *dest, const void *src, size_t count);
void *memmove(void *dest, const void *src, size_t count);
int memcmp(const void *a, const void *b, size_t count);

void *memset(void *dest, int value, size_t count) { return abn_memset(dest, value, count); }
void *memcpy(void *dest, const void *src, size_t count) { return abn_memcpy(dest, src, count); }
void *memmove(void *dest, const void *src, size_t count) { return abn_memmove(dest, src, count); }
int memcmp(const void *a, const void *b, size_t count) { return abn_memcmp(a, b, count); }
