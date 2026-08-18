/*
 * ABN OS - x86_64 Global Descriptor Table.
 *
 * The kernel installs its own GDT instead of relying on the bootloader's.
 * User-mode descriptors and the TSS descriptor slot exist so that future
 * privilege-level transitions do not require reshuffling selectors, but v0
 * never enters ring 3 and never loads a TSS.
 */
#ifndef ARCH_X86_64_GDT_H
#define ARCH_X86_64_GDT_H

#include <abn/status.h>
#include <abn/types.h>

#define ABN_GDT_NULL_SELECTOR        0x00
#define ABN_GDT_KERNEL_CODE_SELECTOR 0x08
#define ABN_GDT_KERNEL_DATA_SELECTOR 0x10
#define ABN_GDT_USER_DATA_SELECTOR   0x18 /* reserved for future ring 3 */
#define ABN_GDT_USER_CODE_SELECTOR   0x20 /* reserved for future ring 3 */
#define ABN_GDT_TSS_SELECTOR         0x28 /* reserved, not loaded in v0 */

abn_status_t abn_gdt_initialize(void);
bool abn_gdt_is_ready(void);

#endif /* ARCH_X86_64_GDT_H */
