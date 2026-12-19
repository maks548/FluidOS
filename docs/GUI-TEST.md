# Framebuffer GUI test

FluidOS opens a small graphical test screen at boot. Press Enter to change the
button's status, Q to return to the terminal, and type `gui` to reopen it.

From PowerShell in `OS_GIT` run:

```powershell
.\scripts\build.ps1
.\scripts\run-qemu.ps1
```

The renderer in `kernel/console_display.c` draws colored rectangles and text
directly into the framebuffer supplied by Limine. `kernel/kernel.c` handles
keyboard events and switches between the test and the terminal. The `gui`
command in `kernel/shell.c` requests the graphical screen.

This is a keyboard-controlled graphics smoke test. Mouse input, a window system
and a desktop are not implemented yet.
