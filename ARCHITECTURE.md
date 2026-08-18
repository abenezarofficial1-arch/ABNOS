# ABN OS — Architecture

ABN OS is organised in layers. A layer may only depend on the layers below it,
and every layer is reached through an interface header in `include/`, never by
reaching into another subsystem's implementation.

```
Layer 8  ABN applications                      (not started)
Layer 7  User space (processes, syscalls)      (not started)
Layer 6  Kernel services (fs, scheduler, ...)  (not started)
Layer 5  Drivers          serial, framebuffer, console, keyboard   [implemented]
Layer 4  Interrupts       IDT, ISR stubs, PIC, IRQ dispatch        [implemented]
Layer 3  Memory           memory map, physical frame allocator     [implemented]
Layer 2  Kernel core      boot sequence, logging, panic, strings   [implemented]
Layer 1  Boot / hardware  Limine protocol, GDT, CPU state          [implemented]
Layer 0  CPU / assembly   ISR stubs, port I/O, control registers   [implemented]
```

## Rules that will not change

1. **Architecture code is isolated.** Anything x86_64-specific lives in
   `src/arch/x86_64` and `include/arch/x86_64`. Generic kernel code never
   includes an `arch/` header for hardware access it could get from a
   subsystem interface.
2. **Drivers are hidden behind neutral interfaces.** The console does not know
   about Limine or pixel formats; it talks to `kernel/framebuffer.h`. Input
   consumers do not know about PS/2; they read `abn_input_event_t`.
3. **Initialization is honest.** Every `*_initialize()` returns an
   `abn_status_t`. The boot screen prints what actually succeeded. No subsystem
   reports `[ OK ]` unless its own verification passed (for example the serial
   driver runs a UART loopback test, the GDT/IDT code reads the descriptor
   tables back after loading them).
4. **No dynamic allocation in v0.** Every subsystem uses fixed storage. The
   physical allocator hands out frames, but nothing in the kernel needs a heap
   yet, so there is no heap.
5. **No hidden failure.** Errors either propagate as `abn_status_t` or reach
   `abn_panic()`, which prints a full diagnostic and halts.

## Boot flow

```
firmware (BIOS or UEFI)
  -> Limine (from the ISO)
  -> abn_kernel_entry            linker.ld ENTRY, higher half at 0xffffffff80000000
  -> abn_kernel_main             src/kernel/kernel.c
       serial      -> log sink
       Limine requests validated (base revision, memmap, hhdm)
       CPU state verified (PE, PG, PAE, IF clear)
       framebuffer -> console -> log sink
       GDT -> IDT + PIC -> memory map -> physical allocator
       input -> timer -> keyboard
       interrupts enabled
       boot screen, then event loop
```

Details per subsystem: [docs/boot.md](docs/boot.md),
[docs/memory.md](docs/memory.md), [docs/interrupts.md](docs/interrupts.md).

## Address space in v0

The kernel is linked at `0xffffffff80000000` (the top 2 GiB, as required by the
Limine protocol and by `-mcmodel=kernel`). Physical memory is reached through
the bootloader's higher-half direct map (HHDM); `abn_phys_to_virt()` and
`abn_virt_to_phys()` are the only sanctioned way to cross that boundary.

v0 keeps running on the page tables Limine built. ABN OS does not own its
virtual address space yet — that is the first task of v0.5 and is what turns
the physical allocator into a real memory manager.

## Where future generations attach

- **Virtual memory (v0.5):** implement `kernel/vmm.h` on top of
  `abn_pmm_alloc_frame()`, then switch CR3 to ABN OS's own page tables.
- **Kernel heap:** allocator over the VMM, needed before any dynamic subsystem.
- **Scheduler / processes (v1):** the interrupt frame in
  `include/kernel/interrupts.h` is already the shape a context switch needs.
- **Filesystem (v1):** a VFS layer under `src/fs`, exposed via `kernel/vfs.h`.
- **User space (v1+):** GDT slots for user code/data and a TSS slot are already
  reserved in `src/arch/x86_64/gdt.c`.
- **GUI (v2+):** the framebuffer interface is deliberately generic; the text
  console is only its first client.
