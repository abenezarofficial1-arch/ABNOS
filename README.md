# ABN OS

**Version 0.0.1 — Generation v0 — Codename "Newborn"**

ABN OS is an operating system built from scratch for x86_64. This repository
contains generation **v0**: the newborn kernel. It boots on real firmware paths
(BIOS and UEFI) through the Limine boot protocol, brings up the CPU, memory,
interrupts, display and keyboard, and stops there — honestly.

v0 is a foundation, not a product. There is no shell, no filesystem, no user
space and no applications yet. See [ROADMAP.md](ROADMAP.md) for what comes next
and [ARCHITECTURE.md](ARCHITECTURE.md) for the layer model everything is built
against.

## What v0 actually does (verified)

Every item below was observed in QEMU on both the BIOS and the UEFI boot path
(see [docs/debugging.md](docs/debugging.md) for how to reproduce):

- Boots from a bootable ISO via Limine (base revision 3), BIOS and UEFI.
- Runs in x86_64 long mode on a bootloader-provided 64 KiB stack.
- COM1 serial logging (115200 8N1) with a UART loopback self-test.
- Linear framebuffer driver + 8x16 text console with scrolling.
- Kernel logging with levels and multiple sinks; kernel panic screen.
- Own GDT (loaded and read back) and IDT with 256 gates.
- All 32 CPU exceptions handled with a full register/CR dump, then panic.
- 8259 PIC remapped, IRQ dispatch, per-line handler registration.
- Physical memory manager: bitmap frame allocator built from the Limine memory map.
- PIT timer at 100 Hz with tick/uptime accounting.
- PS/2 keyboard driver producing architecture-neutral input events.
- Boot screen reporting the real status of each subsystem.

Not implemented in v0: virtual memory management of our own page tables,
scheduling, syscalls, user space, filesystems, networking, GUI toolkit,
packages, AI. Those are later generations, listed in the roadmap.

## Quick start (Linux)

Requirements: `gcc`, `binutils`, `make`, `nasm`, `xorriso`, `mtools`, `git`,
and `qemu-system-x86` + OVMF for testing.

```sh
sudo apt install build-essential nasm xorriso mtools qemu-system-x86 ovmf
make            # builds build/abnos.elf and build/abnos.iso
make run        # boots the ISO in QEMU (BIOS), serial on stdio
make run-uefi   # boots the ISO in QEMU (UEFI/OVMF)
```

The Limine bootloader binaries are downloaded on demand into `build/limine` by
`tools/fetch-limine.sh`; only `include/limine.h` and the Limine license are
vendored here.

## Booting in Oracle VirtualBox

The ISO is a hybrid BIOS/UEFI ISO, which is what VirtualBox expects. This path
has **not** been verified by the authors of this commit (no VirtualBox in the
build environment) — see [docs/debugging.md](docs/debugging.md) for the exact
procedure and for how to capture the serial log from VirtualBox.

## Interacting with v0

After boot the kernel shows the subsystem status screen and a prompt:

- typing echoes characters to both the screen and the serial port,
- `F1` prints uptime, timer ticks, free frames and input statistics,
- `ESC` halts the machine.

## Layout

```
include/abn/        core types, status codes, version, config
include/kernel/     subsystem interfaces (log, console, memory, input, ...)
include/arch/x86_64 architecture interfaces (gdt, idt, pic, io, cpu)
src/kernel/         kernel core, logging, panic, boot sequence
src/drivers/        serial, framebuffer, console, keyboard, font
src/memory/         memory map parsing, physical frame allocator
src/arch/x86_64/    gdt, idt, isr stubs, pic, timer, interrupt dispatch
config/limine.conf  bootloader entry
tools/              limine fetch script, font generator
docs/               subsystem documentation
```

## License

MIT — see [LICENSE](LICENSE). Limine is redistributed under its own license,
see [docs/LIMINE-LICENSE.txt](docs/LIMINE-LICENSE.txt).
