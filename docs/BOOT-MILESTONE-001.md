# Milestone 001: First kernel boot

## Goal

Build and boot a minimal freestanding C kernel for x86-64 in QEMU with UEFI firmware. Limine provides the initial bootloader so this milestone can focus on the kernel and boot handoff.

## Decisions

- Use Limine `v12.12.0` and verify the official binary archive SHA-256 before extraction: `c79f417dbda8f431c6907f1306da83205fe4200130d7d5011786d290e860ff40`.
- Compile a freestanding ELF kernel with the installed LLVM Clang and LLD toolchain.
- Use QEMU's directory-backed virtual FAT disk for the boot files. QEMU's Windows `vvfat` backend requires the `rw` option in this setup, so its guest-visible directory is only the generated `build/esp` tree. It contains copies of the boot files, never a host or physical disk. A distributable ISO is a later milestone.
- Use the QEMU-bundled x86-64 UEFI firmware. Do not attach any host physical disk.
- Print `FluidOS kernel reached` to the emulated serial port and draw a small status panel on the UEFI framebuffer. The first version halted after drawing; keyboard polling was added in Milestone 002.
- Do not require NASM for this milestone; use C/Clang's inline x86 I/O instructions for the serial message.

## Acceptance criteria

1. A documented PowerShell build command fetches Limine only when needed, checks its pinned SHA-256, compiles the kernel, and prepares a UEFI boot directory.
2. A documented PowerShell command launches QEMU with UEFI and only the generated FAT directory attached.
3. QEMU starts Limine, whose menu includes a FluidOS entry and automatically selects it after a short timeout.
4. The serial output contains `FluidOS kernel reached`, and the QEMU window shows `FluidOS kernel reached` plus `first boot succeeded` after the kernel is entered.
5. The QEMU command and scripts do not reference or attach a Windows physical disk.

## Verification

- Run `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1` and confirm successful compilation and image preparation.
- Run `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-qemu.ps1`; allow Limine's timeout to choose FluidOS and confirm the serial message.
- Inspect the QEMU invocation to ensure it attaches only the generated build directory as a virtual FAT disk and uses the bundled UEFI firmware. The x86-64 firmware package supplies a separate variables template; QEMU receives a writable per-project copy in `build/`.

## Non-goals

No custom bootloader, installer, live environment, storage driver, filesystem implementation, GUI, or physical hardware boot is included in this milestone.

## Verified result

On 2026-12-16, the documented build command compiled `kernel/kernel.c` with Clang and linked `build/kernel.elf` with LLD. QEMU 11.1.0 then booted the generated FAT directory through its bundled x86-64 UEFI firmware and Limine v12.12.0. Serial output contained `FluidOS kernel reached`; the QEMU window showed the same message and `first boot succeeded` on a dark framebuffer panel. This confirms the kernel entry point and framebuffer drawing ran in the VM; it does not yet test physical hardware.

## Source files and responsibilities

- `kernel/kernel.c` declares the Limine framebuffer request, initializes COM1, contains the small 5×7 glyph patterns, converts RGB colors to the framebuffer's channel layout, draws the input panel, and connects it to the keyboard reader.
- `kernel/keyboard.c` polls the emulated PS/2 controller, translates Set 1 scan codes to letters and digits, tracks Shift, and reports Backspace and Enter.
- `kernel/keyboard.h` declares the small polling interface shared with the kernel.
- `scripts/build.ps1` compiles the kernel without MMX/SSE until the kernel initializes that processor state.
- `kernel/limine.h` contains only the Limine framebuffer request/response structures and RGB memory-model constant needed by this kernel. Its field layout and request ID match the official 0BSD header linked in the source comment.
- `kernel/linker.ld` places the kernel in the x86-64 higher half, keeps Limine's request-marker and request sections in the ELF, and discards compiler metadata that the freestanding kernel does not need.
- `limine.conf` gives Limine a menu entry and the path to `boot/kernel.elf`.
- `scripts/build.ps1` verifies/downloads Limine, compiles and links the kernel, and copies the files into the generated `build/esp` UEFI volume.
- `scripts/run-qemu.ps1` starts QEMU with its bundled UEFI flash files and the generated FAT volume.

## Sources

- [Limine v12.12.0 release](https://github.com/limine-bootloader/limine/releases/tag/v12.12.0)
- [Limine v12 configuration](https://github.com/limine-bootloader/limine/blob/v12.x/CONFIG.md)
- [QEMU virtual FAT disk documentation](https://www.qemu.org/docs/master/system/images.html#virtual-fat-disk-images)
