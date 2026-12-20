# Milestone 023: Restore a saved user frame

The common interrupt stub now accepts the frame pointer returned by the C
dispatcher. For a Ring 3 syscall, timer IRQ or keyboard IRQ, the dispatcher
copies the complete user frame into the active process record and returns that
copy. Assembly restores its registers and executes `iretq` from the saved
frame. Kernel-originated interrupts still return through their original
stack frame.

Each process record also owns its address-space root and the physical-page
and user-mapping lists for the lifetime of the run. The loader releases those
pages when the process exits.

This verifies the save/restore path for the same process. It does not choose a
different process or change CR3 during interrupt return.

## Verification

The build succeeded. QEMU ran `hello`, returned from its syscalls through the
saved frame, exited to the kernel shell, and then accepted `ps`.

## Limits

There is no run queue or scheduler. Contexts are only restored for the active
process. Switching to another saved frame requires selecting that process's
CR3 and kernel stack before returning from the interrupt; that combined path
has not been enabled.
