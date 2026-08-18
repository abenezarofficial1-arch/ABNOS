# AI context — ABN OS

This file gives an AI assistant (or a new contributor) the minimum context to
work on this repository without breaking its rules.

## What this project is

ABN OS is an operating system written from scratch for x86_64. The repository
currently contains **generation v0 ("Newborn")**: a kernel that boots via
Limine and brings up CPU, memory, interrupts, display and keyboard. It is a
foundation for a future full OS, not an application and not a simulation.

## Hard rules

1. Never claim something works unless it was built and run. "Compiles" is not
   "works"; "boots in QEMU" is not "boots in VirtualBox".
2. Never create fake functionality, stub output that pretends to be real, or
   status lines that are not derived from an actual `abn_status_t`.
3. Never hide an error. Propagate `abn_status_t` or panic.
4. Do not change the architecture (layers, interfaces, boot protocol) without
   updating `ARCHITECTURE.md` in the same change.
5. Every subsystem needs: purpose, interface header, implementation, a way to
   test it, and documentation.
6. Update `ROADMAP.md` statuses only with what was actually observed.

## Conventions

- C11 freestanding, no libc. Use `abn_memset` / `abn_memcpy` / `abn_strlen`
  from `kernel/string.h`.
- All public symbols are prefixed `abn_`; types end in `_t`; headers are
  `include/<area>/<name>.h`.
- Initialization functions are `abn_<subsystem>_initialize()` and return
  `abn_status_t`; readiness is queried with `abn_<subsystem>_is_ready()`.
- No dynamic allocation in v0. Fixed-size storage only.
- Architecture-specific code stays in `src/arch/x86_64` and
  `include/arch/x86_64`.
- Build with `-Werror`; the flag list in the `Makefile` (freestanding,
  `-mno-red-zone`, `-mcmodel=kernel`, no SSE, no PIC) must not be relaxed.

## Where to start reading

1. `ARCHITECTURE.md` — layers and rules.
2. `src/kernel/kernel.c` — Limine requests and the whole boot sequence.
3. `docs/boot.md`, `docs/memory.md`, `docs/interrupts.md`.
4. `ROADMAP.md` — what exists and what is next (v0.5 is virtual memory).

## Testing loop that must be used for any change

```
edit -> make -> make iso -> boot in QEMU (BIOS and UEFI) -> read the serial log -> fix
```

Serial output is the evidence. Screenshots of the framebuffer console are
secondary evidence. VirtualBox verification has to be done by a human on a host
that has it.
