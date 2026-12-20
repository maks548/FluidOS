# Milestone 020: Address-space ownership

The user loader now groups a process's root page table, owned physical pages,
and mapped user pages in an explicit address-space object. ELF loading and
syscall pointer validation operate on the active address space. The address
space is activated for Ring 3 entry and its owned pages are released after
the program exits or faults.

Each launch continues to create a fresh root page table. User mappings occupy
the lower half; the kernel's existing supervisor mappings are copied into the
upper half. User code cannot access supervisor pages at Ring 3.

## Verification

The normal build and RAM filesystem round-trip check passed. QEMU booted the
kernel and accepted `hello` followed by `ps` after the refactor.

## Limits

This is address-space ownership, not concurrent scheduling. Only one user
program runs at a time. Address spaces are destroyed on return, and there is
no per-process kernel stack, saved interrupt frame, timer-driven scheduler, or
context-switch routine yet. Those pieces must be designed before running two
user processes at once.
