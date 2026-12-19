# Milestone 014: First user mode ELF

Enter `hello` in the FluidOS terminal. The shell asks the kernel to load a
separately compiled ELF program and run it in Ring 3. It prints a message and
returns to the shell.

## How it works

- `user/hello.c` uses interrupt 0x80 for write and exit system calls.
- The build links `build/hello.elf` at a user virtual address and embeds its
  bytes in the kernel image.
- `kernel/user.c` validates the ELF headers, allocates pages, maps the user
  segments and stack, and switches to the new page table.
- `kernel/user_entry.S` enters Ring 3 with IRETQ and restores the kernel
  call stack when the program exits. The kernel restores its page table and
  releases the allocated pages.

## Limits

This is one synchronous program at a time. The ELF is embedded at build time.
There is no general executable loader from the filesystem, scheduler,
argument passing or process isolation between multiple running programs yet.
The loader supports a bounded set of x86-64 executable segments. Page
permissions distinguish writable pages, but NX protection is not configured.

Build and run in QEMU using the [Windows guide](DEVELOPMENT_WINDOWS.md).
