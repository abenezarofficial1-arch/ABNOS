# Debugging and testing — ABN OS v0

## Build

```sh
make            # kernel + ISO
make build      # kernel ELF only  (build/abnos.elf)
make iso        # bootable ISO     (build/abnos.iso)
make clean
```

The build is `-Werror` with `-Wall -Wextra -Wconversion -Wshadow` and friends;
warnings are failures on purpose.

## QEMU (what the current status claims are based on)

```sh
make run        # BIOS,  serial on stdio
make run-uefi   # UEFI (OVMF), serial on stdio
make debug      # BIOS, stopped, gdb server on :1234
```

Headless run with a serial log file, which is the most useful form when
capturing evidence:

```sh
qemu-system-x86_64 -M q35 -m 512M -cdrom build/abnos.iso -boot d \
    -serial file:/tmp/abnos.log -display none -no-reboot -no-shutdown
```

Add `-bios /usr/share/ovmf/OVMF.fd` for the UEFI path. With `-monitor stdio`
you can drive the guest keyboard (`sendkey a`, `sendkey f1`, `sendkey esc`) and
capture the framebuffer (`screendump shot.ppm`) without a display.

### gdb

```sh
make debug &
gdb build/abnos.elf -ex 'target remote :1234' -ex 'break abn_kernel_main'
```

The ELF is built with `-g`, and the kernel is loaded exactly at its link
address, so symbols resolve without an `add-symbol-file` offset.

## What each subsystem prints

Serial is the source of truth. Boot progress lines (`[ OK ]` / `[FAIL]`) are
printed as each step completes, so if the machine hangs, the failing step is
the one *after* the last line. Debug builds additionally dump the full
bootloader memory map.

`F1` in the running kernel prints uptime, timer ticks, free frames and input
statistics — a quick way to confirm the timer IRQ and keyboard are alive.
`ESC` halts.

## Oracle VirtualBox (NOT yet verified)

VirtualBox is not available in the environment this kernel was developed in, so
no claim is made about it. The intended procedure:

1. Build `build/abnos.iso` on Linux (or WSL) and copy it to the host.
2. VirtualBox → **New**
   - Type: *Other*, Version: *Other/Unknown (64-bit)*
   - Memory: 512 MB or more
   - No hard disk needed.
3. Settings → **System** → *Enable EFI* off for the BIOS path, on for the
   UEFI path (both are on the same ISO; test them separately).
4. Settings → **Storage** → attach `abnos.iso` to the optical drive.
5. Settings → **Serial Ports** → Port 1: enable, Port Mode *Raw File*,
   path e.g. `C:\abnos-serial.log`. This file is the boot log and is the first
   thing to look at if the screen stays blank.
6. Start the VM. Expected: the Limine menu, then the ABN OS boot screen with
   `[ OK ]` lines, then the `abn>` prompt that echoes typed keys.

If the screen is blank but the serial log shows `[FAIL] Framebuffer`, the guest
did not provide a linear framebuffer — report the log, do not assume.
