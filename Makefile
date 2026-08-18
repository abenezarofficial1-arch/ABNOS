# ABN OS v0 - build system.
#
#   make            build the kernel ELF and the bootable ISO
#   make build      build the kernel ELF only
#   make iso        build the bootable ISO (build/abnos.iso)
#   make run        boot the ISO in QEMU (BIOS) with serial on stdio
#   make run-uefi   boot the ISO in QEMU (UEFI/OVMF)
#   make debug      boot in QEMU stopped, waiting for gdb on :1234
#   make clean      remove build artifacts
#
# The kernel is built freestanding with the host gcc; no cross compiler is
# required, but the flags below must not be relaxed.

ARCH        := x86_64
KERNEL_NAME := abnos.elf
ISO_NAME    := abnos.iso

CC      := gcc
LD      := ld
NASM    := nasm

BUILD_DIR    := build
OBJ_DIR      := $(BUILD_DIR)/obj
ISO_ROOT     := $(BUILD_DIR)/iso_root
LIMINE_DIR   := $(BUILD_DIR)/limine
KERNEL_ELF   := $(BUILD_DIR)/$(KERNEL_NAME)
ISO_IMAGE    := $(BUILD_DIR)/$(ISO_NAME)
OVMF_FIRMWARE := /usr/share/ovmf/OVMF.fd

CFLAGS := \
    -std=gnu11 \
    -O2 \
    -g \
    -Wall \
    -Wextra \
    -Werror \
    -Wshadow \
    -Wundef \
    -Wconversion \
    -Wsign-conversion \
    -Wmissing-prototypes \
    -Wstrict-prototypes \
    -ffreestanding \
    -fno-builtin \
    -fno-stack-protector \
    -fno-stack-check \
    -fno-lto \
    -fno-PIC \
    -fno-pie \
    -fno-omit-frame-pointer \
    -ffunction-sections \
    -fdata-sections \
    -m64 \
    -march=x86-64 \
    -mabi=sysv \
    -mno-80387 \
    -mno-mmx \
    -mno-sse \
    -mno-sse2 \
    -mno-red-zone \
    -mcmodel=kernel

CPPFLAGS := -Iinclude -MMD -MP

LDFLAGS := \
    -m elf_x86_64 \
    -nostdlib \
    -static \
    -z max-page-size=0x1000 \
    -z noexecstack \
    --gc-sections \
    -T linker.ld

NASMFLAGS := -f elf64 -g -F dwarf -Wall

C_SOURCES   := $(shell find src -name '*.c' | LC_ALL=C sort)
ASM_SOURCES := $(shell find src -name '*.asm' | LC_ALL=C sort)
OBJECTS     := $(patsubst src/%.c,$(OBJ_DIR)/%.c.o,$(C_SOURCES)) \
               $(patsubst src/%.asm,$(OBJ_DIR)/%.asm.o,$(ASM_SOURCES))
DEPS        := $(patsubst %.o,%.d,$(filter %.c.o,$(OBJECTS)))

QEMU_COMMON := -M q35 -m 512M -cdrom $(ISO_IMAGE) -boot d \
               -serial stdio -no-reboot -no-shutdown

.PHONY: all build iso run run-uefi debug clean limine help

all: iso

build: $(KERNEL_ELF)

$(KERNEL_ELF): $(OBJECTS) linker.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

$(OBJ_DIR)/%.c.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJ_DIR)/%.asm.o: src/%.asm
	@mkdir -p $(dir $@)
	$(NASM) $(NASMFLAGS) $< -o $@

limine: $(LIMINE_DIR)/limine

$(LIMINE_DIR)/limine:
	./tools/fetch-limine.sh

iso: $(ISO_IMAGE)

$(ISO_IMAGE): $(KERNEL_ELF) config/limine.conf $(LIMINE_DIR)/limine
	rm -rf $(ISO_ROOT)
	mkdir -p $(ISO_ROOT)/boot/limine $(ISO_ROOT)/EFI/BOOT
	cp $(KERNEL_ELF) $(ISO_ROOT)/boot/$(KERNEL_NAME)
	cp config/limine.conf $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/limine-bios.sys \
	   $(LIMINE_DIR)/limine-bios-cd.bin \
	   $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/BOOTX64.EFI $(LIMINE_DIR)/BOOTIA32.EFI $(ISO_ROOT)/EFI/BOOT/
	xorriso -as mkisofs -R -r -J \
	    -b boot/limine/limine-bios-cd.bin \
	    -no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus \
	    -apm-block-size 2048 \
	    --efi-boot boot/limine/limine-uefi-cd.bin \
	    -efi-boot-part --efi-boot-image --protective-msdos-label \
	    $(ISO_ROOT) -o $@
	$(LIMINE_DIR)/limine bios-install $@

run: $(ISO_IMAGE)
	qemu-system-x86_64 $(QEMU_COMMON)

run-uefi: $(ISO_IMAGE)
	qemu-system-x86_64 $(QEMU_COMMON) -bios $(OVMF_FIRMWARE)

debug: $(ISO_IMAGE)
	qemu-system-x86_64 $(QEMU_COMMON) -s -S

clean:
	rm -rf $(OBJ_DIR) $(ISO_ROOT) $(KERNEL_ELF) $(ISO_IMAGE)

distclean: clean
	rm -rf $(BUILD_DIR)

help:
	@echo "make build | iso | run | run-uefi | debug | clean | distclean"

-include $(DEPS)
