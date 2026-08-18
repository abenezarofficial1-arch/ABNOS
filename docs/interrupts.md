# Interrupts — ABN OS v0

Status: **tested**. CPU exceptions were verified with a deliberate divide error
(full register dump followed by panic); IRQ0 (PIT) and IRQ1 (keyboard) were
both observed firing continuously in QEMU BIOS and UEFI.

## Layout

```
vector 0..31    CPU exceptions      -> diagnostic dump -> panic
vector 32..47   hardware IRQs 0..15 -> registered handler -> PIC EOI
vector 48..255  unexpected/spurious -> counted and logged, no panic
```

## Path of an interrupt

```
CPU ─► IDT gate ─► abn_isr_stub_<n>        src/arch/x86_64/boot/isr.asm
                    push dummy error code (for vectors that have none)
                    push vector, save all GPRs, clear DF
                 ─► abn_interrupt_dispatch  src/arch/x86_64/interrupts.c
                 ─► restore GPRs, drop vector/error, iretq
```

The stub table `abn_isr_stub_table` is generated with a NASM macro for all 256
vectors, so the frame layout in `include/kernel/interrupts.h` is identical for
every vector, with or without a CPU-pushed error code.

## Exception diagnostics

On any vector 0..31 the kernel prints the exception name, vector, error code,
`RIP`, `CS`, `RFLAGS`, `RSP`, `SS`, all general purpose registers and `CR0`,
`CR2`, `CR3`, `CR4`. For page faults it also decodes the error code
(present/protection, read/write, user/supervisor, instruction fetch). Then it
panics: v0 has no process to kill, so continuing would be dishonest.

## IRQs

The legacy 8259 PIC is remapped to vectors 32..47 (`src/arch/x86_64/pic.c`) so
IRQ vectors never collide with exception vectors. All lines start masked;
`abn_irq_register()` installs a handler and unmasks the line (opening the
cascade line 2 automatically for slave IRQs). EOI is sent by the dispatcher
after the handler returns, so handlers cannot forget it.

APIC/IOAPIC and MSI are v1 topics; the PIC is sufficient and simpler for a
single-CPU newborn kernel.

## Rules for handlers

- Handlers run with interrupts disabled (interrupt gates, not trap gates).
- Handlers must not block, allocate, or log large amounts of text.
- Handlers hand data to the rest of the kernel through lock-free structures;
  the keyboard driver, for example, only pushes an event into a ring buffer
  that the kernel loop drains.
