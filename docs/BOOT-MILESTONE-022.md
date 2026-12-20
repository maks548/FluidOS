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

At this milestone the frame was captured but not restored. The follow-up
[milestone 023](BOOT-MILESTONE-023.md) adds same-process frame restoration.
There is still no scheduler or timer-driven task switch.
