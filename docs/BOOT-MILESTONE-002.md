# Milestone 002: Keyboard input

## Goal

Read a short line from the emulated PS/2 keyboard, display it on the framebuffer, support Backspace, and submit it with Enter. This milestone verifies input only; typed text is not interpreted as commands yet.

## How it works

1. `kernel/keyboard.c` reads the PS/2 controller status from I/O port `0x64`. Status bit 0 means a byte is waiting.
2. When a byte is ready, the driver reads it from port `0x60` and translates supported Set 1 scan codes into letters, digits, space, Backspace, or Enter.
3. The driver tracks Shift key press/release codes. Extended keys and mouse data are ignored.
4. `kernel/kernel.c` keeps up to 30 characters in a null-terminated buffer and redraws the framebuffer input panel after each change.
5. Backspace removes the last character. Enter prints `Typed: ...` through the emulated COM1 serial port, clears the input, and shows `enter received` on screen.

The loop polls the keyboard instead of using interrupts. `cli` keeps interrupts disabled because this kernel does not have its own interrupt descriptor table or interrupt handlers yet. The polling loop uses the x86 `pause` instruction while it waits for input.

The build disables MMX and SSE instructions for now. A debug trace showed Clang using SSE to initialize the input buffer before the kernel had enabled that processor state; the resulting invalid-opcode exception caused a triple fault. We can enable those instructions after adding the required CPU setup.

## Run it

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-qemu.ps1
```

Click the QEMU window, type a line, and press Enter. The text should appear in the panel, then Enter should clear the line and show the confirmation. The submitted text also appears in the PowerShell serial output.

## Current limits

- This is a QEMU PS/2 keyboard demo, not a general keyboard driver. Many modern physical computers use USB keyboards and may not provide a PS/2 controller.
- The keymap follows the classic US Set 1 scan-code layout; keyboard layouts, Caps Lock, punctuation, and most extended keys are not implemented.
- The input buffer holds at most 30 characters.
- Commands are not executed. Enter only submits the line to the serial output.
- Interrupt handling is not implemented, so the kernel polls and keeps maskable interrupts disabled.

## References

- [OSDev Wiki: PS/2 keyboard](https://wiki.osdev.org/PS/2_Keyboard)
- [OSDev Wiki: i8042 PS/2 controller](https://wiki.osdev.org/%228042%22_PS/2_Controller)
