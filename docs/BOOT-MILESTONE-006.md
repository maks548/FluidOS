# Milestone 006: Commands and physical memory

## Result

The shell now uses a command table. Run `help` to see the available commands. New commands include
`uname`, `history`, `mem`, `memmap` and `pages`.

The kernel requests the Limine memory map. `mem` reports usable RAM at boot, and `memmap`
prints physical ranges and their types in hexadecimal. These values depend on the machine.

The physical page allocator in `kernel/pmm.c` tracks usable and allocated 4 KiB pages
with two bitmaps. It excludes page zero and only manages complete usable pages below 4 GiB.
`pages` reports managed and free page counts. Allocation returns a physical address.
The kernel does not yet map these pages into a virtual address space or use them for general allocation.

At boot the kernel allocates two pages and releases them, reporting the result on COM1.
The allocator is currently single CPU and has no locking.

## Verification

Build and run using the [Windows guide](DEVELOPMENT_WINDOWS.md). In QEMU enter `help`,
`mem`, `pages` and `memmap`. The PowerShell serial output should include
`Physical page allocator check passed`.

The Limine structures and request ID follow the
[Limine protocol header](https://github.com/limine-bootloader/limine-protocol/blob/trunk/include/limine.h).

## Next steps

Add an interrupt descriptor table and exception handlers, then interrupt driven input and a timer.
Virtual memory and a heap can build on the page allocator. A filesystem, user processes and
system calls are needed before a user space installer can run.
