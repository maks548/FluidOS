# Milestone 024: Timer-driven user run queue

The shell can prepare user processes with `spawn path` and start all ready
processes with `run`. Each ready process owns an ELF image mapping, CR3, user
stack, kernel stack and initial Ring 3 frame. On a timer IRQ from Ring 3, the
dispatcher saves the current frame and selects the next ready or running
process. It switches the active address space and TSS `RSP0`, then returns
through the selected frame. User exit and handled user faults advance to the
next runnable process. Once the queue is empty, the kernel restores the
original shell stack and CR3.

A direct command such as `hello` prepares one process and starts the queue.
Processes can be queued first to run them under the same scheduler:

```text
spawn hello
spawn hello
run
ps
```

## Verification

The build and RAM filesystem round-trip check passed. QEMU ran two queued
`hello` processes, returned control to the shell, and accepted `ps`. The
timer scheduling check used a temporary CPU workload in the embedded test
program; the original `user/hello.c` was restored before the final build.

## Limits

The run queue is limited to the eight process history slots. There are no
priorities, sleep/wakeup, signals, process arguments, parent/child relation,
or preemption during kernel-mode work. Programs share the existing syscall
and output model. Timer fairness and faulting-process recovery need further
stress tests before adding richer process features.
