# FluidOS Project Plan

## Vision

FluidOS is an independently developed operating system and a learning project. It will have its own kernel rather than being a Linux distribution. LunariaOS is a visual reference for a future fluid, cohesive graphical experience; it is not a codebase or technical base for FluidOS.

## Initial target

- Architecture: x86-64.
- Firmware: UEFI.
- Development host: Windows, with PowerShell instructions.
- Runtime: QEMU virtual machine; do not write to a physical disk during early development.
- Languages: C for the kernel, with small amounts of assembly where the CPU requires it.
- First milestone: boot a virtual FAT volume in QEMU using UEFI, enter Limine's small boot menu, start the FluidOS kernel, show a status message through the serial port and framebuffer, and accept a short line of keyboard input. A distributable ISO can come later.

## Learning sequence

1. Prepare a free build and emulation environment on Windows.
2. Use an existing bootloader and a documented boot protocol to load a minimal x86-64 kernel. Learn what firmware, bootloader, kernel, compiler, linker, and emulator each do.
3. Add a small FluidOS boot menu. At this stage, menu entries can select how the kernel starts; an installer or live environment is future userspace work.
4. Learn CPU startup, exceptions, interrupts, memory maps, and paging in small working steps.
5. Once the kernel can boot reliably, study and implement a custom bootloader as a separate milestone.
6. Add a text console and a small set of built-in shell commands before beginning graphical output and GUI work.

## Current development order

- The kernel has virtual TTY consoles, a command table, a boot memory map, a physical page allocator, CPU exception handlers and a RAM filesystem.
- The legacy PIC routes timer and keyboard interrupts. The shell can display elapsed time with `uptime`.
- The kernel now loads its own GDT and TSS and assigns a separate double fault stack.
- The kernel heap uses the Limine direct map and physical pages for small allocations.
- The QEMU data disk stores filesystem snapshots across restarts.
- The terminal editor supports multiline text and saving with Ctrl+S.
- The kernel runs the read-only `/bin/hello` ELF from the boot filesystem in Ring 3.
- A QEMU installer creates a bootable UEFI image on a dedicated marked virtual disk.
- Writable binary files are available through `writehex` and `appendhex`, with four 8 KiB ELF payload slots. See [Milestone 017](docs/BOOT-MILESTONE-017.md).
- Basic process IDs, run states and an eight-entry history are available through `ps` and `wait`; see [Milestone 018](docs/BOOT-MILESTONE-018.md).
- User stacks now have unmapped guard pages on both sides; see [Milestone 019](docs/BOOT-MILESTONE-019.md).
- Address-space root tables and owned pages are grouped per user run; see [Milestone 020](docs/BOOT-MILESTONE-020.md).
- Each process history slot has a kernel stack and saved kernel RSP; see [Milestone 021](docs/BOOT-MILESTONE-021.md).
- Complete Ring 3 interrupt frames and CR3 are now saved in process records; see [Milestone 022](docs/BOOT-MILESTONE-022.md).
- The interrupt return path restores the active process from its saved frame; see [Milestone 023](docs/BOOT-MILESTONE-023.md).
- Timer-driven round-robin scheduling now selects another ready/running process frame, CR3 and kernel stack; see [Milestone 024](docs/BOOT-MILESTONE-024.md).
- User processes can block with the `sleep(ticks)` syscall and are marked ready by timer ticks; see [Milestone 025](docs/BOOT-MILESTONE-025.md). QEMU interactive sleep/resume verification is still pending.
- Next, stress-test timer fairness, sleep/resume and process-fault recovery.
- Next, add virtual memory management and guard pages.
- Build virtual memory management and a kernel heap on top of physical pages.
- Add storage and persistent filesystems, user mode processes and system calls before building an installer.
- Continue toward a graphical desktop after the core interfaces are stable.

See [Milestone 006](docs/BOOT-MILESTONE-006.md), [Milestone 007](docs/BOOT-MILESTONE-007.md), [Milestone 008](docs/BOOT-MILESTONE-008.md), [Milestone 009](docs/BOOT-MILESTONE-009.md), [Milestone 010](docs/BOOT-MILESTONE-010.md) and [Milestone 011](docs/BOOT-MILESTONE-011.md) for current limits and commands.

## Working agreement

- Keep shared project documentation and source code in English.
- Keep personal Polish explanations in `LEARNING_PL.local.md`, which Git ignores.
- Explain commands and concepts before using them; make small changes that can be reviewed and committed as milestones.
- Build and boot in QEMU before considering any real hardware.

## First acceptance checkpoint

From a documented PowerShell workflow, build a UEFI-bootable virtual FAT volume, launch it in QEMU, select a FluidOS entry, see the kernel terminal, enter built-in `help`, `clear`, `echo`, and `about` commands, and edit input with Backspace. No disk installation, ISO, desktop GUI, external program execution, or physical hardware support is required for this checkpoint.
