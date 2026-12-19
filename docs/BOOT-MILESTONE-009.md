# Milestone 009: Timer and keyboard interrupts

The kernel remaps the legacy PIC and programs the PIT for approximately 100 ticks
per second. IRQ0 increments a kernel tick counter. The `uptime` command displays
elapsed time since the timer started in seconds.

IRQ1 reads PS/2 scan codes into a 256-byte queue. The main loop translates queued
events and passes them to the active TTY. When there is no event, the CPU waits
with `hlt` until an interrupt arrives. Both IRQ handlers acknowledge the PIC.

## Verification

Build and run with the [Windows guide](DEVELOPMENT_WINDOWS.md). Enter `uptime`
twice several seconds apart and check that the value increases. Type commands
and switch between TTYs to exercise keyboard input.

## Limits

This uses the legacy PIC, PIT and PS/2 keyboard available in the QEMU setup.
Only IRQ0 and IRQ1 are unmasked. The queue drops new scan codes when full.
There is no APIC support, scheduler or wall clock yet. The tick count is an
approximation of elapsed time and can drift.
