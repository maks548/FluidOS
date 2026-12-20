# Milestone 018: Process run records

FluidOS assigns a process ID to each user ELF launch and keeps the eight most
recent launch records. Records show the executable path, current state, and
exit code for completed programs. The shell commands `ps` and `wait PID` list
and inspect these records. `wait` reports the current state; because program
execution is synchronous, records are already complete by the time the shell
accepts another command.

States are `loading`, `running`, `exited`, `faulted` and `load-failed`. A user
program returning zero is `exited`; a nonzero return or handled user fault is
`faulted`. Failed ELF loading creates a `load-failed` record.

## Try it

```text
hello
ps
wait 1
```

Each new launch receives the next PID. The history is an in-memory ring of
eight entries and is lost on reboot. PID wraparound is not specially handled.

## Limits

The loader still runs one user program synchronously. There is no scheduler,
background process, process signals, parent/child relationship, or context
switching. `wait` inspects an already completed record rather than blocking.
The kernel retains the existing single-process address-space and syscall
model.

## Verification

The kernel builds with the documented PowerShell build command. A QEMU run
accepted `hello`, `ps` and `wait 1` from the shell; the serial log recorded all
three commands. Process output is rendered on the guest console.
