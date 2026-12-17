# Milestone 004: Built-in shell commands

## Goal

Turn submitted keyboard lines into simple commands handled by the FluidOS kernel.

## What changed

- `kernel/shell.c` parses command names without case sensitivity. `kernel/shell.h` defines the parser's command results.
- `kernel/kernel.c` executes `help`, `clear`, `echo TEXT`, and `about`, and displays recent commands and output in the framebuffer terminal.
- Unknown commands show an error and suggest `help`. Empty lines are ignored. Enter runs a command; Backspace edits the input before submission.
- `scripts/build.ps1` compiles and links the shell module into the kernel.

## Try it

Build and run with the PowerShell commands in `docs/DEVELOPMENT_WINDOWS.md`, then click the QEMU window and enter:

```text
help
echo hello fluidos
about
clear
```

## How this differs from a Linux shell

These are built-in kernel commands. The kernel does not yet load programs, access files, or provide a userspace process environment. `echo` just writes its argument into the terminal history. This milestone is a small command interpreter, not an installer or a general-purpose shell.

## Limits

- Input remains limited to 30 supported characters; output history holds 12 short lines.
- The keyboard still uses polling and a limited US Set 1 PS/2 mapping.
- Commands are fixed in the kernel source. There are no variables, pipes, scripts, filesystem commands, or external programs.
- Verify this in QEMU; the experimental kernel is not ready for physical hardware.
