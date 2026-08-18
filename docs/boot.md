# Boot — ABN OS v0

Status: **tested** on QEMU BIOS and QEMU UEFI (OVMF). Not yet verified on
Oracle VirtualBox or on physical hardware.

## Why Limine

ABN OS needs long mode, a linear framebuffer, a memory map and a higher-half
direct map on both BIOS and UEFI machines. Limine (protocol base revision 3)
provides all of that and hands the kernel a machine that is already in 64-bit
mode with paging enabled, which removes an entire class of early-boot bugs
from v0. Writing our own bootloader is a v1+ topic, not a v0 topic.

## Requests

`src/kernel/kernel.c` declares the Limine requests, all placed in the
`.limine_requests` section (with start/end markers, as base revision >= 2
requires them to be honoured):

| Request            | Used for                                             |
| ------------------ | ---------------------------------------------------- |
| base revision 3    | protocol version handshake, checked at runtime       |
| bootloader info    | printed on the boot screen                           |
| framebuffer        | display output                                       |
| memory map         | physical memory manager                              |
| HHDM               | physical <-> virtual translation                     |
| stack size (64 KiB)| guarantees a usable kernel stack                     |

If the base revision is unsupported, or the memory map or HHDM response is
missing, the kernel panics instead of guessing.

## Kernel image

`linker.ld` links the kernel at `0xffffffff80000000` with four `PT_LOAD`
segments (`limine_requests`, `text`, `rodata`, `data`). The entry symbol is
`abn_kernel_entry`.

## Boot sequence

Implemented in `abn_kernel_main()`, in this order and for these reasons:

1. **Serial** — the only output that survives a broken framebuffer.
2. **Bootloader validation** — refuse to run on an unsupported protocol.
3. **CPU environment** — verify PE, PG, PAE and that interrupts are disabled.
4. **Kernel stack** — verify the stack-size request was honoured.
5. **Framebuffer, console** — visual output, registered as a second log sink.
6. **GDT** — ABN OS's own segments before installing interrupt gates.
7. **IDT + PIC** — exceptions become survivable diagnostics from here on.
8. **Memory map, physical allocator**.
9. **Input, timer, keyboard** — IRQ sources last, then `sti`.
10. **Boot screen**, then the event loop.

Each step records an `abn_status_t` and is echoed to serial as it happens, so a
hang is localised to the step after the last printed line.

## ISO layout

```
/boot/abnos.elf                 kernel
/boot/limine/limine.conf        boot entry
/boot/limine/limine-bios.sys    BIOS stage
/boot/limine/limine-bios-cd.bin El Torito BIOS boot image
/boot/limine/limine-uefi-cd.bin El Torito EFI boot image
/EFI/BOOT/BOOTX64.EFI           UEFI boot
/EFI/BOOT/BOOTIA32.EFI          32-bit UEFI boot
```

Built by `make iso`, which then runs `limine bios-install` on the image so the
same ISO boots on BIOS and UEFI machines.
