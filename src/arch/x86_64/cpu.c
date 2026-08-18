/*
 * ABN OS - x86_64 CPU identification helpers.
 */
#include <arch/x86_64/cpu.h>

void abn_cpu_vendor_string(char out[13])
{
    uint32_t eax, ebx, ecx, edx;

    __asm__ volatile("cpuid"
                     : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
                     : "a"(0));

    /* Leaf 0 returns the 12-character vendor string in EBX, EDX, ECX. */
    for (int i = 0; i < 4; i++) {
        out[i] = (char)((ebx >> (i * 8)) & 0xFF);
        out[4 + i] = (char)((edx >> (i * 8)) & 0xFF);
        out[8 + i] = (char)((ecx >> (i * 8)) & 0xFF);
    }
    out[12] = '\0';
}
