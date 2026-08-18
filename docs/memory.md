# Memory — ABN OS v0

Status: memory map parsing and physical allocator initialization are
**tested** (QEMU BIOS and UEFI). `abn_pmm_alloc_frame()` / `abn_pmm_free_frame()`
are **implemented** but nothing in v0 calls them at runtime yet, so they are not
marked tested.

## Model

```
Limine memory map ──► abn_memory_initialize()  (src/memory/memory.c)
                        │  statistics: total / usable / reserved
                        └► abn_pmm_initialize() (src/memory/physical.c)
                             bitmap frame allocator, 4 KiB frames
```

Virtual memory is **not** managed by ABN OS in v0. The kernel runs on the page
tables Limine created, including the higher-half direct map (HHDM). All
physical accesses go through:

```c
void           *abn_phys_to_virt(abn_phys_addr_t phys);
abn_phys_addr_t abn_virt_to_phys(void *virt);
```

which simply add or subtract the HHDM offset reported by the bootloader. When
v0.5 introduces ABN OS's own page tables, these two functions are the only
place that has to change for existing callers.

## Physical frame allocator

- Flat bitmap, one bit per 4 KiB frame, covering frame 0 up to the highest
  usable address in the memory map.
- Bit set = in use. Everything starts as in use; only regions the bootloader
  reports as `USABLE` are released. Reserved, ACPI, framebuffer,
  kernel-and-modules and bootloader-reclaimable memory therefore can never be
  handed out (v0 deliberately does not reclaim bootloader memory, because the
  kernel still uses the bootloader's page tables and responses).
- The bitmap lives in the first usable region large enough to hold it, page
  aligned and never at physical address 0; its own frames are re-reserved
  immediately after the map is populated.
- Frame 0 is permanently reserved so that a physical address of 0 can be used
  as an error value.
- Allocation scans from a rotating index so repeated allocations do not rescan
  the same used prefix.

Observed on QEMU (512 MiB guest, BIOS): 770 MiB total mapped, 510 MiB usable,
130629 free frames. Under UEFI the firmware keeps more memory, which the
allocator reports honestly rather than assuming a fixed layout.

## Known limitations

- No virtual memory manager, no kernel heap, no guard pages.
- No support for regions above the highest usable address (MMIO holes are
  outside the bitmap by construction).
- Single global allocator, no locking — safe only because v0 is single-CPU and
  never allocates from interrupt context.
