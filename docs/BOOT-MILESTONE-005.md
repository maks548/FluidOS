# Milestone 005: Kernel TTY consoles

## What is running

FluidOS now has two virtual text terminals. Each has its own screen buffer, input line, command history and scrollback. The shell reads completed lines through the TTY interface and writes its output back to that terminal.

## Controls

| Key | Action |
| --- | --- |
| Alt+F1 / Alt+F2 | Switch between the two terminals |
| Left / Right | Move the input cursor |
| Home / End | Move to the start or end of the input |
| Backspace / Delete | Remove a character |
| Up / Down | Recall previous commands or the current draft |
| Shift+Page Up / Shift+Page Down | Browse the screen scrollback |
| Enter | Submit the line |

Try `help`, `echo hello`, `about` and `clear`. Run several commands to fill the screen, then use Shift+Page Up to browse earlier rows. Typing returns to the live view.

## Code

- `kernel/tty.c` and `kernel/tty.h` own the 80×25 screen, 128 rows of scrollback, line editing and eight entries of command history. `tty_write` writes text and `tty_read_line` reads a submitted line without blocking.
- `kernel/keyboard.c` translates the emulated PS/2 scan codes into key events.
- `kernel/console_display.c` renders the selected TTY to the Limine framebuffer and redraws changed cells.
- `kernel/shell.c` interprets commands and writes results through the TTY interface.
- `kernel/kernel.c` connects the keyboard, active terminal, shell and display.

## Current limits

The TTY interface is internal to the kernel. FluidOS does not yet expose device files such as `/dev/tty1`, system calls, user processes, POSIX terminal settings or ANSI escape sequences. Input uses a US PS/2 mapping and polling. Interrupt handling and USB keyboards are future work.

## Run in QEMU

From the repository directory, run the build and launch scripts described in [the Windows guide](DEVELOPMENT_WINDOWS.md). The kernel is experimental and currently targets QEMU.
