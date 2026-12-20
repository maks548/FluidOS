# Milestone 021: Per-process kernel stack state

Each user process history slot now owns a 16 KiB kernel stack. Before entering
Ring 3, the loader points `TSS.RSP0` at that process's stack so syscalls and
user faults enter the kernel on process-owned memory. The previous TSS stack
pointer is restored when the synchronous user run returns.

The saved kernel RSP used by `user_return` is stored in the process record.
`user_enter` receives a pointer to that field and records the kernel call
frame there before executing `iretq`. This removes the saved stack value from
the single global assembly variable.

## Verification

The build succeeded. QEMU booted the kernel, ran `hello`, returned to the
shell, and accepted `ps` after the assembly and TSS changes.

## Limits

The kernel stack is selected only when a synchronous user run starts. There
is no scheduler, timer-driven context switch, or saved user interrupt frame.
The process history ring has eight entries, so its per-run kernel stacks are
reused with the same ring slots.
