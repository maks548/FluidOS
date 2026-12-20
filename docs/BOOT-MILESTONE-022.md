# Milestone 022: Saved user interrupt frames

The common interrupt frame now includes the user RSP and SS that the CPU
pushes when entering the kernel from Ring 3. On every user syscall, IRQ, or
exception, the active process record receives a copy of the complete saved
register set, vector, error code, RIP, CS, RFLAGS, user RSP and SS. The record
also stores the process CR3.

## Verification

The build succeeded. QEMU ran `hello`, returned to the shell, and accepted
`ps` after the interrupt-frame capture change.

## Limits

The saved frame is currently diagnostic process state; it is not restored to
resume a process. Interrupt handlers still return through the original frame
on the active kernel stack. There is no scheduler or timer-driven task switch.
Frame restoration, address-space activation, TSS stack selection and safe
timer/keyboard scheduling need to be implemented together before concurrent
execution is enabled.
