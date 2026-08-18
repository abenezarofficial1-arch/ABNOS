/*
 * ABN OS - x86_64 kernel linker script.
 *
 * The Limine protocol requires the kernel to be linked at or above
 * 0xffffffff80000000 (the topmost 2 GiB), which is also what -mcmodel=kernel
 * assumes. The Limine request objects get their own PT_LOAD segment so the
 * bootloader can find them via the request delimiters.
 *
 * Adapted from the reference layout in the Limine C template.
 */

OUTPUT_FORMAT(elf64-x86-64)
ENTRY(abn_kernel_entry)

PHDRS
{
    limine_requests PT_LOAD;
    text            PT_LOAD;
    rodata          PT_LOAD;
    data            PT_LOAD;
}

SECTIONS
{
    . = 0xffffffff80000000;

    .limine_requests : {
        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))
    } :limine_requests

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .text : {
        *(.text .text.*)
    } :text

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .rodata : {
        *(.rodata .rodata.*)
    } :rodata

    .note.gnu.build-id : {
        *(.note.gnu.build-id)
    } :rodata

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .data : {
        *(.data .data.*)
    } :data

    /* .bss must stay last in the data segment so the ELF file does not
     * carry megabytes of zeroes. */
    .bss : {
        *(.bss .bss.*)
        *(COMMON)
    } :data

    /DISCARD/ : {
        *(.eh_frame*)
        *(.note .note.*)
        *(.comment)
    }
}
