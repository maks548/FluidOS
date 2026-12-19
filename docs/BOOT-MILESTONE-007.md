# Milestone 007: CPU exception handlers

The kernel installs an interrupt descriptor table (IDT) with entries for CPU exceptions
0 through 31. Assembly stubs save registers and pass the exception number, error code
and instruction address to the C dispatcher.

At boot the kernel executes an INT3 breakpoint. Its handler increments a counter and
returns to the interrupted code. The serial log should show `Exception handler check passed`.
Other exceptions are logged and halt the CPU. Page faults also report CR2.

The IDT uses the code segment selector provided by the boot environment. Maskable
interrupts remain disabled. Hardware interrupt routing, a kernel GDT and TSS, dedicated
exception stacks and recovery from faults are future work. Double faults do not yet
have a separate stack.

Build and run with the [Windows guide](DEVELOPMENT_WINDOWS.md). The physical page
allocator check should still pass, and the shell should remain usable.
