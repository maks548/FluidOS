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

The kernel build passed and QEMU booted the rebuilt kernel. For the interactive
check, `user/hello.c` was temporarily changed to sleep for 100 ticks before
printing. `spawn hello` followed by `run` returned to the shell while the
process slept. After the wake tick, `ps` showed PID 1 as ready, and a second
`run` resumed it; the program printed its greeting and returned to the shell.
The temporary change to `user/hello.c` was reverted before the final build.

## Next

Verify sleep/resume interactively in QEMU, including a process sleeping with
no other ready process, then stress timer fairness and fault recovery.
