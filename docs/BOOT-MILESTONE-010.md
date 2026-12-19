# Milestone 010: Kernel GDT and TSS

The kernel loads its own global descriptor table (GDT) and task state segment (TSS).
The GDT provides 64-bit kernel code and data descriptors. The TSS contains a kernel
stack pointer and a dedicated stack for double faults through IST1.

The double fault IDT entry selects IST1. The stacks are statically allocated and
do not yet have guard pages. User mode and per-CPU TSS instances are future work.

## Verification

The QEMU serial log should report `GDT and TSS check passed`,
`Exception handler check passed` and `Physical page allocator check passed`.
The check reads the active code and task selectors. It does not deliberately
trigger a double fault. The shell and `uptime` should remain usable.
