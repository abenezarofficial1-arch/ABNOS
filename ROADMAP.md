# ABN OS — Roadmap

Status vocabulary used everywhere in this repository:

| Status         | Meaning                                                        |
| -------------- | -------------------------------------------------------------- |
| `planned`      | designed on paper only, no code                                 |
| `in progress`  | code exists, does not fully work yet                            |
| `implemented`  | code exists and is complete for its stated scope                |
| `tested`       | observed working on at least one boot path, with evidence       |
| `stable`       | tested on BIOS + UEFI + VirtualBox and unchanged for a release  |

Nothing is marked `tested` unless it was actually run.

## v0 — Newborn (current)

| Subsystem                       | Status                                  |
| ------------------------------- | --------------------------------------- |
| Limine boot, BIOS ISO           | tested (QEMU BIOS)                      |
| Limine boot, UEFI ISO           | tested (QEMU + OVMF)                    |
| Boot in Oracle VirtualBox       | implemented, **not verified yet**       |
| Long mode entry, kernel stack   | tested                                  |
| Serial COM1 logging             | tested                                  |
| Framebuffer driver              | tested (1024x768x32, QEMU)              |
| Text console (8x16 font)        | tested                                  |
| Kernel logging + panic          | tested (panic observed on real faults)  |
| GDT                             | tested                                  |
| IDT + 256 stubs                 | tested                                  |
| CPU exception handling + dump   | tested (deliberate #DE, full dump)      |
| PIC remap + IRQ dispatch        | tested (IRQ0, IRQ1 both firing)         |
| Memory map parsing              | tested                                  |
| Physical frame allocator        | implemented; init tested, alloc/free not exercised at runtime |
| PIT timer 100 Hz                | tested (uptime advances correctly)      |
| PS/2 keyboard + input events    | tested (keys echoed, F1, ESC)           |
| Boot status screen              | tested                                  |

## v0.5 — Virtual memory

- planned: own page tables (PML4) built by ABN OS, CR3 switch
- planned: kernel heap allocator
- planned: guard pages for the kernel stack, TSS + IST for double faults
- planned: higher-half remap independent of the bootloader's HHDM

## v1 — Kernel services

- planned: preemptive scheduler and kernel threads
- planned: processes, ELF loading, syscalls, ring 3
- planned: VFS + first real filesystem
- planned: block device driver (AHCI)
- planned: text shell as the first user-space program

## v2 — System environment

- planned: window/compositor primitives over the framebuffer
- planned: ABN application model and package format
- planned: device manager, PCI enumeration, USB stack
- planned: networking stack

## v3+ — Ecosystem

- planned: developer toolchain and SDK
- planned: ABN Store
- planned: AI integration (Abeni runtime)

Anything not in this document does not exist.
