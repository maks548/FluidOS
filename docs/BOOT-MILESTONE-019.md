# Milestone 019: User stack guard pages

The private address space created for a user ELF now reserves an unmapped page
immediately below and above its four-page user stack. A stack access past
either boundary causes a user page fault, which the existing fault path
records as a failed process and returns to the kernel shell.

The stack occupies virtual addresses starting at `0x800000`; the low guard is
at `0x7ff000` and the high guard starts at `0x804000`. The ELF loader checks
that neither guard resolves to a mapped physical page after mapping the stack.

## Verification

The normal build and RAM filesystem round-trip check passed. QEMU booted the
kernel and accepted the `hello` user program after this change.

## Limits

The guard pages are not yet exercised by a dedicated user program that
overflows its stack. This does not add a general virtual memory manager,
dynamic allocation, demand paging, or scheduler context switching.
