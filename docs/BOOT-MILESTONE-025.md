# Milestone 025: Blocking and timer wakeup

User syscall 3 implements `sleep(ticks)`. A nonzero delay stores a wake tick,
marks the calling process blocked and saves its complete Ring 3 interrupt
frame. The scheduler runs another ready process or returns to the shell when
no process is ready. Timer interrupts mark expired blocked processes ready;
`run` can later resume them from their saved frame. A zero delay returns
immediately. `ps` and `wait pid` show the `blocked` and `ready` states.

The process table does not reuse a blocked process slot. The existing limit
of eight process records applies. Sleep uses timer ticks, not wall-clock
seconds.

## Verification

The kernel build passed. QEMU booted the rebuilt kernel to `GUI test opened`.
The interactive test session did not provide a reliable way to observe shell
commands or process state, so sleep/resume behavior is not yet claimed as
QEMU-verified. The temporary test change to `user/hello.c` was reverted.

## Next

Verify sleep/resume interactively in QEMU, including a process sleeping with
no other ready process, then stress timer fairness and fault recovery.
